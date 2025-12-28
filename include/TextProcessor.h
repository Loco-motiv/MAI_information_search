#include <string>
#include <vector>

struct sb_stemmer;

class TextProcessor
{
public:
    TextProcessor();
    ~TextProcessor();

    TextProcessor(const TextProcessor&)            = delete;
    TextProcessor& operator=(const TextProcessor&) = delete;

    std::vector<std::string> process(const std::string& input);

private:
    struct sb_stemmer* stemmer;
    std::string stem_word(const std::string& word);
};