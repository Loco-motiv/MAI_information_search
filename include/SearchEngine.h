#include "Index.h"
#include "TextProcessor.h"

#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <string>
#include <vector>

class SearchEngine
{
public:
    SearchEngine();
    ~SearchEngine() = default;

    void init(const std::string& config_path);

    void run_search_ui();
    void run_web_server();

private:
    void fetch_and_print_metadata(const std::vector<std::string>& doc_ids);
    std::vector<std::string> fetch_metadata_for_web(const std::vector<std::string>& doc_ids);

    std::unique_ptr<mongocxx::instance> mongo_inst;
    std::unique_ptr<mongocxx::client> client;
    mongocxx::database db;
    mongocxx::collection collection;

    TextProcessor processor;
    Indexer indexer;
};