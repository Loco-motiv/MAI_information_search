import sys
import time
import yaml
import requests
import xml.etree.ElementTree as ET
from urllib.parse import urldefrag

from scrapy.crawler import CrawlerProcess
from scrapy.spiders import SitemapSpider
from pymongo import MongoClient


def download_xml(url):
    r = requests.get(url, timeout=30)
    r.raise_for_status()
    return r.content


def extract_sitemaps(index_url, include_prefix):
    xml_bytes = download_xml(index_url)
    root = ET.fromstring(xml_bytes)
    ns = {"sm": "http://www.sitemaps.org/schemas/sitemap/0.9"}
    sitemaps = []
    for loc in root.findall(".//sm:loc", ns):
        url = loc.text.strip()
        if url.startswith(include_prefix):
            sitemaps.append(url)
    return sitemaps


class MongoPipeline:
    def open_spider(self, spider):
        cfg = spider.config
        self.client = MongoClient(cfg["db"]["uri"])
        self.db = self.client[cfg["db"]["name"]]
        self.collection = self.db[cfg["db"]["collection"]]

    def close_spider(self, spider):
        self.client.close()

    def process_item(self, item, spider):
        self.collection.update_one({"url": item["url"]}, {"$set": item}, upsert=True)
        return item


class DomainSitemapSpider(SitemapSpider):
    name = "domain_sitemap"

    def __init__(self, config, only_domain, **kwargs):
        self.config = config
        self.only_domain = only_domain
        self.limit = config["logic"]["per_domain_limit"]
        self.counter = 0

        domain_cfg = config["logic"]["sitemap_indexes"][only_domain]

        self.sitemap_urls = extract_sitemaps(
            domain_cfg["index"], domain_cfg["include_prefix"]
        )

        print(f"{only_domain}: loaded {len(self.sitemap_urls)} sitemap(s)")

        super().__init__(**kwargs)

    def parse(self, response):
        if self.counter >= self.limit:
            return
        self.counter += 1
        if self.counter % 100 == 0:
            print(f"[{self.only_domain}] scraped {self.counter}")

        if self.only_domain == "mk":
            title = response.xpath(
                '//h1[contains(@class,"article__title")]/text()'
            ).get()
            paras = response.xpath(
                '//div[contains(@class,"article__body")]//p/text()'
            ).getall()
        elif self.only_domain == "interfax":
            title = response.xpath('//h1[@itemprop="headline"]/text()').get()
            paras = response.xpath(
                '//article[@itemprop="articleBody"]//p/text()'
            ).getall()
        else:
            title = ""
            paras = []

        title = title.strip() if title else ""

        paras_clean = [p.strip() for p in paras if p.strip()]
        body_text = " ".join(paras_clean)

        text = f"{title} {body_text}".strip()

        yield {
            "url": self.normalize_url(response.url),
            "text": text,
            "source": self.only_domain,
            "fetched_at": int(time.time()),
        }

    @staticmethod
    def normalize_url(url):
        url, _ = urldefrag(url)
        return url.rstrip("/")

    def closed(self, reason):
        print(f"Spider for {self.only_domain} finished: {self.counter} pages")


def main():
    with open(sys.argv[1]) as f:
        config = yaml.safe_load(f)

    settings = {
        "USER_AGENT": config["logic"]["user_agent"],
        "DOWNLOAD_DELAY": config["logic"]["delay"],
        "ITEM_PIPELINES": {"__main__.MongoPipeline": 300},
        "ROBOTSTXT_OBEY": True,
        "LOG_LEVEL": "INFO",
    }

    process = CrawlerProcess(settings)

    process.crawl(DomainSitemapSpider, config=config, only_domain="mk")
    process.crawl(DomainSitemapSpider, config=config, only_domain="interfax")

    process.start()


if __name__ == "__main__":
    main()
