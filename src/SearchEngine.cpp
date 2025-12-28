#include "SearchEngine.h"

#include "httplib.h"

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/oid.hpp>
#include <codecvt>
#include <iostream>
#include <locale>
#include <sstream>
#include <yaml-cpp/yaml.h>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

SearchEngine::SearchEngine()
{
    mongo_inst = std::make_unique<mongocxx::instance>();
}

void SearchEngine::init(const std::string& config_path)
{
    YAML::Node config = YAML::LoadFile(config_path);

    std::string uri_str   = config["db"]["uri"].as<std::string>();
    std::string db_name   = config["db"]["name"].as<std::string>();
    std::string coll_name = config["db"]["collection"].as<std::string>();

    client     = std::make_unique<mongocxx::client>(mongocxx::uri{ uri_str });
    db         = (*client)[db_name];
    collection = db[coll_name];

    std::cout << "Indexing collection: " << coll_name << "..." << std::endl;

    auto cursor = collection.find({});
    for (auto&& doc : cursor)
    {
        std::string oid = doc["_id"].get_oid().value.to_string();
        std::string text;
        if (doc["text"] && doc["text"].type() == bsoncxx::type::k_string)
        {
            text = doc["text"].get_string().value.data();
        }
        indexer.add_document(oid, processor.process(text));
    }
    std::cout << "Indexing finished!" << std::endl;
}

void SearchEngine::fetch_and_print_metadata(const std::vector<std::string>& doc_ids)
{
    if (doc_ids.empty())
    {
        std::cout << "No documents found." << std::endl;
        return;
    }

    bsoncxx::builder::basic::array id_array;
    for (const auto& id_str : doc_ids)
    {
        id_array.append(bsoncxx::oid{ id_str });
    }

    auto filter = make_document(kvp("_id", make_document(kvp("$in", id_array))));

    mongocxx::options::find opts{};
    opts.projection(make_document(kvp("url", 1)));

    auto cursor = collection.find(filter.view(), opts);

    std::cout << "\n--- Search Results ---" << std::endl;
    int count = 1;
    for (auto&& doc : cursor)
    {
        std::string url = "No URL";
        if (doc["url"] && doc["url"].type() == bsoncxx::type::k_string)
        {
            url = doc["url"].get_string().value.data();
        }
        std::cout << count++ << ". " << url << std::endl;
    }
    std::cout << "----------------------\n"
              << std::endl;
}

void SearchEngine::run_search_ui()
{
    while (true)
    {
        std::wstring wquery;
        std::wcout << L"Enter search query (AND/OR/NOT/exit/launch): ";
        if (!std::getline(std::wcin, wquery) || wquery == L"exit")
        {
            break;
        }
        if (wquery == L"launch")
        {
            run_web_server();
        }

        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        std::string query = converter.to_bytes(wquery);

        auto query_tokens = processor.process(query);

        auto matched_ids = indexer.execute_query(query_tokens);

        fetch_and_print_metadata(matched_ids);
    }
}

std::vector<std::string> SearchEngine::fetch_metadata_for_web(const std::vector<std::string>& doc_ids)
{
    if (doc_ids.empty())
    {
        return {};
    }

    std::vector<std::string> results;

    bsoncxx::builder::basic::array id_array;
    for (const auto& id_str : doc_ids)
    {
        id_array.append(bsoncxx::oid{ id_str });
    }

    auto filter = bsoncxx::builder::basic::make_document(
        bsoncxx::builder::basic::kvp("_id",
                                     bsoncxx::builder::basic::make_document(
                                         bsoncxx::builder::basic::kvp("$in", id_array))));

    mongocxx::options::find opts{};
    opts.projection(bsoncxx::builder::basic::make_document(
        bsoncxx::builder::basic::kvp("url", 1)));

    auto cursor = collection.find(filter.view(), opts);

    for (auto&& doc : cursor)
    {
        if (doc["url"] && doc["url"].type() == bsoncxx::type::k_string)
        {
            results.push_back(std::string(doc["url"].get_string().value));
        }
    }

    return results;
}

void SearchEngine::run_web_server()
{
    httplib::Server svr;

    svr.Get("/", [](const httplib::Request&, httplib::Response& res)
            { res.set_content("<h1>Search Engine is Running</h1>", "text/html"); });

    svr.Get("/search", [&](const httplib::Request& req, httplib::Response& res)
            {
        std::string query = req.get_param_value("q");
        auto tokens = processor.process(query);
        auto matched_ids = indexer.execute_query(tokens);

        std::stringstream html;
        html << "<html><head><meta charset='UTF-8'></head><body>";
        html << "<h2>Результаты по запросу: " << query << "</h2>";
        html << "<ul>";

        if (matched_ids.empty()) {
            html << "<li>Ничего не найдено</li>";
        } else {
            auto results = fetch_metadata_for_web(matched_ids);
            for (const auto& url : results) {
                html << "<li><a href='" << url << "'>" << url << "</a></li>";
            }
        }

        html << "</ul><br><a href='/'>Назад</a></body></html>";
        res.set_content(html.str(), "text/html"); });

    std::cout << "Server started at http://localhost:8080" << std::endl;
    svr.listen("0.0.0.0", 8080);
}