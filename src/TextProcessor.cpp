#include "TextProcessor.h"

#include <iostream>
#include <libstemmer.h>
#include <utf8proc.h>

#ifdef _WIN32
#include <basetsd.h>
#endif

TextProcessor::TextProcessor()
{
    stemmer = sb_stemmer_new("russian", "UTF_8");
}

TextProcessor::~TextProcessor()
{
    if (stemmer)
    {
        sb_stemmer_delete(stemmer);
    }
}

std::vector<std::string> TextProcessor::process(const std::string& input)
{
    std::vector<std::string> tokens;
    if (input.empty())
    {
        return tokens;
    }

    uint8_t* lower_raw      = nullptr;
    utf8proc_ssize_t result = utf8proc_map(
        (const uint8_t*)input.c_str(),
        0,
        &lower_raw,
        (utf8proc_option_t)(UTF8PROC_CASEFOLD | UTF8PROC_NULLTERM | UTF8PROC_COMPOSE | UTF8PROC_STABLE));

    if (result < 0 || lower_raw == nullptr)
    {
        return tokens;
    }

    std::string lower_str((char*)lower_raw);
    free(lower_raw);

    const uint8_t* ptr = (const uint8_t*)lower_str.c_str();
    int32_t codepoint;
    utf8proc_ssize_t n;
    std::string current_token;

    while ((n = utf8proc_iterate(ptr, -1, &codepoint)) > 0)
    {
        utf8proc_category_t cat = utf8proc_category(codepoint);

        if (cat == UTF8PROC_CATEGORY_LU || cat == UTF8PROC_CATEGORY_LL || cat == UTF8PROC_CATEGORY_LO)
        {
            current_token.append((char*)ptr, (size_t)n);
        }
        else
        {
            if (!current_token.empty())
            {
                if (current_token == "and" || current_token == "or" || current_token == "not")
                {
                    tokens.push_back(current_token);
                }
                else
                {
                    tokens.push_back(stem_word(current_token));
                }
                current_token.clear();
            }
        }
        ptr += n;
    }

    if (!current_token.empty())
    {
        tokens.push_back(stem_word(current_token));
    }

    return tokens;
}

std::string TextProcessor::stem_word(const std::string& word)
{
    if (!stemmer)
    {
        return word;
    }

    const sb_symbol* stemmed = sb_stemmer_stem(
        stemmer,
        (const sb_symbol*)word.c_str(),
        (int)word.length());

    return std::string((const char*)stemmed);
}