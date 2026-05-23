#include "formula.h"

#include "FormulaAST.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <sstream>
#include <string>

using namespace std::literals;

//--------FormulaError--------

std::ostream& operator<<(std::ostream& output, FormulaError fe) {
    return output << fe.ToString();
}

FormulaError::FormulaError(Category category): category_(category) {

}

bool FormulaError::operator==(FormulaError rhs) const
{
    return category_ == rhs.category_;
}

std::string_view FormulaError::ToString() const
{
    static const std::string ARITHMETIC = "#ARITHM!";
    static const std::string VALUE = "#VALUE!";
    static const std::string REF = "#REF!";
    switch (category_) {
    case Category::Arithmetic:
        return ARITHMETIC;
        break;
    case Category::Value:
        return VALUE;
        break;
    case Category::Ref:
        return REF;
        break;
    default:
        assert(false);
        break;
    }
}

FormulaError::Category FormulaError::GetCategory() const
{
    return category_;
}


//-----Formula-------
namespace {
class Formula : public FormulaInterface {
public:
    explicit Formula(std::string expression) try : ast_(ParseFormulaAST(expression)){

    } catch(...) {
        throw FormulaException("");
    }
    Value Evaluate(const SheetInterface& sheet) const override {
        auto lamb = [&sheet](Position pos) -> CellInterface::Value{
            auto cell = sheet.GetCell(pos);
            if (cell == nullptr) {
                return 0.0;
            }
            auto value = cell->GetValue();
            if (std::holds_alternative<double>(value)) {
                return std::get<double>(value);
            }
            if (std::holds_alternative<std::string>(value)) {
                std::string str = std::get<std::string>(value);
                if (str.empty()) {
                    return 0.0;
                } else {
                    try {
                        std::size_t pos;
                        double rezult = stod(str, &pos);
                        if (pos != str.length()) {
                            return FormulaError(FormulaError::Category::Value);
                        }
                        return rezult;
                    } catch (...) {
                        return FormulaError(FormulaError::Category::Value);
                    }
                }
            } else {
                return FormulaError(FormulaError::Category::Value);
            }
        };

        try {
            double res = ast_.Execute(lamb);
            return res;
        } catch(const FormulaError& f_er) {
            return f_er;
        }
    }
    std::string GetExpression() const override {
        std::ostringstream oss;
        ast_.PrintFormula(oss);
        return oss.str();
    }
    std::vector<Position> GetReferencedCells() const override {
        std::vector<Position> result;
        for(auto pos: ast_.GetCells()) {
            if (!pos.IsValid()) {
                throw InvalidPositionException("Uncorrect position");
            }
            if (result.empty() || !(result.back() == pos)) {
                result.push_back(pos);
            }
        }
        return result;
    }
private:
    FormulaAST ast_;
};
}  // namespace

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression) {
    return std::make_unique<Formula>(std::move(expression));
}
