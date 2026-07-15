#include "SampleJsonUtil.h"
#include <cctype>
#include <optional>
#include <sstream>

namespace SampleJsonUtil
{
    namespace
    {
        std::string EscapeString(const std::string& text)
        {
            std::string result;
            result.reserve(text.size());
            for (char c : text)
            {
                if (c == '"' || c == '\\')
                {
                    result += '\\';
                }
                result += c;
            }
            return result;
        }

        void SkipWhitespace(const std::string& text, size_t& pos)
        {
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])))
            {
                ++pos;
            }
        }

        bool ParseString(const std::string& text, size_t& pos, std::string& out)
        {
            if (pos >= text.size() || text[pos] != '"')
            {
                return false;
            }
            ++pos; // opening quote

            std::string result;
            while (pos < text.size() && text[pos] != '"')
            {
                if (text[pos] == '\\' && pos + 1 < text.size())
                {
                    ++pos;
                    result += text[pos];
                }
                else
                {
                    result += text[pos];
                }
                ++pos;
            }

            if (pos >= text.size())
            {
                return false; // closing quote not found
            }
            ++pos; // closing quote
            out = std::move(result);
            return true;
        }

        bool ParseNumber(const std::string& text, size_t& pos, double& out)
        {
            size_t start = pos;
            while (pos < text.size() &&
                   (std::isdigit(static_cast<unsigned char>(text[pos])) ||
                    text[pos] == '-' || text[pos] == '+' || text[pos] == '.' ||
                    text[pos] == 'e' || text[pos] == 'E'))
            {
                ++pos;
            }
            if (pos == start)
            {
                return false;
            }

            try
            {
                out = std::stod(text.substr(start, pos - start));
            }
            catch (const std::exception&)
            {
                return false;
            }
            return true;
        }

        bool ExpectChar(const std::string& text, size_t& pos, char expected)
        {
            SkipWhitespace(text, pos);
            if (pos >= text.size() || text[pos] != expected)
            {
                return false;
            }
            ++pos;
            return true;
        }

        bool ParseSampleObject(const std::string& text, size_t& pos, Sample& outSample)
        {
            if (!ExpectChar(text, pos, '{'))
            {
                return false;
            }

            std::optional<std::string> id;
            std::optional<std::string> name;
            std::optional<double> avgProductionTimeMin;
            std::optional<double> yieldRate;
            std::optional<double> stock;

            SkipWhitespace(text, pos);
            while (pos < text.size() && text[pos] != '}')
            {
                std::string key;
                if (!ParseString(text, pos, key) || !ExpectChar(text, pos, ':'))
                {
                    return false;
                }
                SkipWhitespace(text, pos);

                if (key == "id" || key == "name")
                {
                    std::string value;
                    if (!ParseString(text, pos, value))
                    {
                        return false;
                    }
                    (key == "id" ? id : name) = value;
                }
                else if (key == "avgProductionTimeMin" || key == "yieldRate" || key == "stock")
                {
                    double value = 0.0;
                    if (!ParseNumber(text, pos, value))
                    {
                        return false;
                    }
                    if (key == "avgProductionTimeMin") avgProductionTimeMin = value;
                    else if (key == "yieldRate") yieldRate = value;
                    else stock = value;
                }
                else
                {
                    return false; // 알 수 없는 필드
                }

                SkipWhitespace(text, pos);
                if (pos < text.size() && text[pos] == ',')
                {
                    ++pos;
                    SkipWhitespace(text, pos);
                }
            }

            if (!ExpectChar(text, pos, '}'))
            {
                return false;
            }

            if (!id || !name || !avgProductionTimeMin || !yieldRate || !stock)
            {
                return false; // 필수 필드 누락
            }

            outSample = Sample(*id, *name, *avgProductionTimeMin, *yieldRate, static_cast<int>(*stock));
            return true;
        }
    }

    std::string Serialize(const std::vector<Sample>& samples)
    {
        std::ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < samples.size(); ++i)
        {
            const Sample& sample = samples[i];
            oss << "  {\n";
            oss << "    \"id\": \"" << EscapeString(sample.GetId()) << "\",\n";
            oss << "    \"name\": \"" << EscapeString(sample.GetName()) << "\",\n";
            oss << "    \"avgProductionTimeMin\": " << sample.GetAvgProductionTimeMin() << ",\n";
            oss << "    \"yieldRate\": " << sample.GetYieldRate() << ",\n";
            oss << "    \"stock\": " << sample.GetStock() << "\n";
            oss << "  }" << (i + 1 < samples.size() ? "," : "") << "\n";
        }
        oss << "]\n";
        return oss.str();
    }

    std::vector<Sample> Deserialize(const std::string& jsonText, bool& ok)
    {
        std::vector<Sample> result;
        size_t pos = 0;

        if (!ExpectChar(jsonText, pos, '['))
        {
            ok = false;
            return {};
        }

        SkipWhitespace(jsonText, pos);
        while (pos < jsonText.size() && jsonText[pos] != ']')
        {
            Sample sample("", "", 0.0, 0.0, 0);
            if (!ParseSampleObject(jsonText, pos, sample))
            {
                ok = false;
                return {};
            }
            result.push_back(std::move(sample));

            SkipWhitespace(jsonText, pos);
            if (pos < jsonText.size() && jsonText[pos] == ',')
            {
                ++pos;
                SkipWhitespace(jsonText, pos);
            }
        }

        if (!ExpectChar(jsonText, pos, ']'))
        {
            ok = false;
            return {};
        }

        ok = true;
        return result;
    }
}
