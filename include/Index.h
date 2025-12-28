#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

struct Posting
{
    int term_id;
    std::vector<std::string> doc_ids;
};

struct ForwardEntry
{
    std::string doc_id;
    std::vector<int> term_ids;
};

class Indexer
{
public:
    void add_document(const std::string& mongo_id, const std::vector<std::string>& tokens);

    std::vector<std::string> search_and(const std::vector<std::string>& query_tokens);
    std::vector<std::string> execute_query(const std::vector<std::string>& tokens);

private:
    std::vector<std::string> op_and(const std::vector<std::string>& v1, const std::vector<std::string>& v2);
    std::vector<std::string> op_or(const std::vector<std::string>& v1, const std::vector<std::string>& v2);
    std::vector<std::string> op_not(const std::vector<std::string>& v1, const std::vector<std::string>& v2);

    std::vector<std::string> get_postings(const std::string& term) const;
    struct TermEntry
    {
        std::string term;
        int id;
        bool operator<(const TermEntry& other) const { return term < other.term; }
    };

    std::vector<TermEntry> dictionary;
    std::vector<Posting> inverted_index;
    std::vector<ForwardEntry> forward_index;
    int next_term_id = 0;

    int get_term_id(const std::string& term) const;
    int get_or_create_term_id(const std::string& term);
    void add_to_inverted_index(int term_id, const std::string& doc_id);

    std::vector<std::string> intersect(const std::vector<std::string>& v1, const std::vector<std::string>& v2);
};