#include "OrderJsonUtil.h"
#include <cctype>
#include <optional>
#include <sstream>

namespace OrderJsonUtil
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

        bool ParseOrderObject(const std::string& text, size_t& pos, Order& outOrder)
        {
            if (!ExpectChar(text, pos, '{'))
            {
                return false;
            }

            std::optional<std::string> orderId;
            std::optional<std::string> sampleId;
            std::optional<std::string> customerName;
            std::optional<double> quantity;
            std::optional<std::string> status;
            std::optional<std::string> orderedAt;
            std::optional<double> requiredProductionQuantity;
            std::optional<std::string> productionStartedAt;

            SkipWhitespace(text, pos);
            while (pos < text.size() && text[pos] != '}')
            {
                std::string key;
                if (!ParseString(text, pos, key) || !ExpectChar(text, pos, ':'))
                {
                    return false;
                }
                SkipWhitespace(text, pos);

                if (key == "orderId" || key == "sampleId" || key == "customerName" ||
                    key == "status" || key == "orderedAt" || key == "productionStartedAt")
                {
                    std::string value;
                    if (!ParseString(text, pos, value))
                    {
                        return false;
                    }
                    if (key == "orderId") orderId = value;
                    else if (key == "sampleId") sampleId = value;
                    else if (key == "customerName") customerName = value;
                    else if (key == "status") status = value;
                    else if (key == "orderedAt") orderedAt = value;
                    else productionStartedAt = value;
                }
                else if (key == "quantity" || key == "requiredProductionQuantity")
                {
                    double value = 0.0;
                    if (!ParseNumber(text, pos, value))
                    {
                        return false;
                    }
                    if (key == "quantity") quantity = value;
                    else requiredProductionQuantity = value;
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

            if (!orderId || !sampleId || !customerName || !quantity || !status || !orderedAt)
            {
                return false; // 필수 필드 누락
            }

            // requiredProductionQuantity/productionStartedAt은 선택 필드다 (Phase 9 이전 파일과의 하위 호환).
            outOrder = Order(*orderId, *sampleId, *customerName, static_cast<int>(*quantity),
                OrderStatusFromString(*status), *orderedAt,
                requiredProductionQuantity ? static_cast<int>(*requiredProductionQuantity) : -1,
                productionStartedAt ? *productionStartedAt : "");
            return true;
        }
    }

    std::string Serialize(const std::vector<Order>& orders)
    {
        std::ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < orders.size(); ++i)
        {
            const Order& order = orders[i];
            oss << "  {\n";
            oss << "    \"orderId\": \"" << EscapeString(order.GetOrderId()) << "\",\n";
            oss << "    \"sampleId\": \"" << EscapeString(order.GetSampleId()) << "\",\n";
            oss << "    \"customerName\": \"" << EscapeString(order.GetCustomerName()) << "\",\n";
            oss << "    \"quantity\": " << order.GetQuantity() << ",\n";
            oss << "    \"status\": \"" << ToString(order.GetStatus()) << "\",\n";
            oss << "    \"orderedAt\": \"" << EscapeString(order.GetOrderedAt()) << "\",\n";
            oss << "    \"requiredProductionQuantity\": " << order.GetRequiredProductionQuantity() << ",\n";
            oss << "    \"productionStartedAt\": \"" << EscapeString(order.GetProductionStartedAt()) << "\"\n";
            oss << "  }" << (i + 1 < orders.size() ? "," : "") << "\n";
        }
        oss << "]\n";
        return oss.str();
    }

    std::vector<Order> Deserialize(const std::string& jsonText, bool& ok)
    {
        std::vector<Order> result;
        size_t pos = 0;

        if (!ExpectChar(jsonText, pos, '['))
        {
            ok = false;
            return {};
        }

        SkipWhitespace(jsonText, pos);
        while (pos < jsonText.size() && jsonText[pos] != ']')
        {
            Order order("", "", "", 0);
            if (!ParseOrderObject(jsonText, pos, order))
            {
                ok = false;
                return {};
            }
            result.push_back(std::move(order));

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
