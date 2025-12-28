#include "Index.h"

void Indexer::add_document(const std::string& mongo_id, const std::vector<std::string>& tokens)
{
    std::vector<int> current_doc_term_ids;
    for (const auto& token : tokens)
    {
        int tid = get_or_create_term_id(token);
        current_doc_term_ids.push_back(tid);
        add_to_inverted_index(tid, mongo_id);
    }
    std::sort(current_doc_term_ids.begin(), current_doc_term_ids.end());
    current_doc_term_ids.erase(std::unique(current_doc_term_ids.begin(), current_doc_term_ids.end()), current_doc_term_ids.end());
    forward_index.push_back({ mongo_id, current_doc_term_ids });
}

int Indexer::get_term_id(const std::string& term) const
{
    TermEntry target{ term, 0 };
    auto it = std::lower_bound(dictionary.begin(), dictionary.end(), target);
    if (it != dictionary.end() && it->term == term)
    {
        return it->id;
    }
    return -1;
}

std::vector<std::string> Indexer::get_postings(const std::string& term) const
{
    int tid = get_term_id(term);
    if (tid == -1)
    {
        return {};
    }

    auto it = std::lower_bound(inverted_index.begin(), inverted_index.end(), tid,
                               [](const Posting& p, int id)
                               { return p.term_id < id; });

    if (it != inverted_index.end() && it->term_id == tid)
    {
        return it->doc_ids;
    }
    return {};
}

std::vector<std::string> Indexer::op_and(const std::vector<std::string>& v1, const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    std::set_intersection(v1.begin(), v1.end(), v2.begin(), v2.end(), std::back_inserter(res));
    return res;
}

std::vector<std::string> Indexer::op_or(const std::vector<std::string>& v1, const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    std::set_union(v1.begin(), v1.end(), v2.begin(), v2.end(), std::back_inserter(res));
    return res;
}

std::vector<std::string> Indexer::op_not(const std::vector<std::string>& v1, const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    std::set_difference(v1.begin(), v1.end(), v2.begin(), v2.end(), std::back_inserter(res));
    return res;
}

std::vector<std::string> Indexer::execute_query(const std::vector<std::string>& tokens)
{
    if (tokens.empty())
    {
        return {};
    }
    std::vector<std::string> result;
    std::string last_op = "AND";
    bool first_term     = true;

    for (const auto& token : tokens)
    {
        if (token == "and" || token == "or" || token == "not")
        {
            last_op = token;
            continue;
        }

        std::vector<std::string> current_postings = get_postings(token);

        if (first_term)
        {
            result     = current_postings;
            first_term = false;
        }
        else
        {
            if (last_op == "and")
            {
                result = op_and(result, current_postings);
            }
            else if (last_op == "or")
            {
                result = op_or(result, current_postings);
            }
            else if (last_op == "not")
            {
                result = op_not(result, current_postings);
            }
            last_op = "AND";
        }
    }
    return result;
}

int Indexer::get_or_create_term_id(const std::string& term)
{
    TermEntry target{ term, 0 };
    auto it = std::lower_bound(dictionary.begin(), dictionary.end(), target);
    if (it != dictionary.end() && it->term == term)
    {
        return it->id;
    }
    int new_id = next_term_id++;
    dictionary.insert(it, { term, new_id });
    return new_id;
}

void Indexer::add_to_inverted_index(int term_id, const std::string& doc_id)
{
    auto it = std::lower_bound(inverted_index.begin(), inverted_index.end(), term_id,
                               [](const Posting& p, int id)
                               { return p.term_id < id; });

    if (it != inverted_index.end() && it->term_id == term_id)
    {
        if (it->doc_ids.empty() || it->doc_ids.back() != doc_id)
        {
            it->doc_ids.push_back(doc_id);
        }
    }
    else
    {
        inverted_index.insert(it, { term_id, { doc_id } });
    }
}

std::vector<std::string> Indexer::search_and(const std::vector<std::string>& query_tokens)
{
    if (query_tokens.empty())
    {
        return {};
    }

    std::vector<const std::vector<std::string>*> lists_to_intersect;
    for (const auto& token : query_tokens)
    {
        int tid = get_term_id(token);
        if (tid == -1)
        {
            return {};
        }

        auto it = std::lower_bound(inverted_index.begin(), inverted_index.end(), tid,
                                   [](const Posting& p, int id)
                                   { return p.term_id < id; });

        if (it != inverted_index.end() && it->term_id == tid)
        {
            lists_to_intersect.push_back(&(it->doc_ids));
        }
    }

    std::sort(lists_to_intersect.begin(), lists_to_intersect.end(),
              [](const std::vector<std::string>* a, const std::vector<std::string>* b)
              {
                  return a->size() < b->size();
              });

    std::vector<std::string> result = *lists_to_intersect[0];
    for (size_t i = 1; i < lists_to_intersect.size(); ++i)
    {
        result = intersect(result, *lists_to_intersect[i]);
        if (result.empty())
        {
            break;
        }
    }
    return result;
}

std::vector<std::string> Indexer::intersect(const std::vector<std::string>& v1, const std::vector<std::string>& v2)
{
    std::vector<std::string> res;
    size_t i = 0, j = 0;
    while (i < v1.size() && j < v2.size())
    {
        if (v1[i] == v2[j])
        {
            res.push_back(v1[i]);
            i++;
            j++;
        }
        else if (v1[i] < v2[j])
        {
            i++;
        }
        else
        {
            j++;
        }
    }
    return res;
}