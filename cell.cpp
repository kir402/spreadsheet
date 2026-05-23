#include "cell.h"
#include "sheet.h"

#include <cassert>
#include <iostream>
#include <string>
#include <optional>
#include <algorithm>

namespace cell_utilites {
bool FindCycleRef(const Sheet& sheet, Position find_pos, Position cell_pos){
    // Получаем ячейку по текущей позиции
    const CellInterface* current_cell = sheet.GetCell(cell_pos);
    if (!current_cell) {
        return false; // Ячейка не существует
    }

    // Получаем список ссылок текущей ячейки
    std::vector<Position> referenced_cells = current_cell->GetReferencedCells();

    // Проверяем прямые ссылки текущей ячейки
    for (const Position& ref_pos : referenced_cells) {
        if (ref_pos == find_pos) {
            return true; // Нашли искомую позицию в прямых ссылках
        }
    }

    // Рекурсивно проверяем ссылки всех зависимых ячеек
    for (const Position& ref_pos : referenced_cells) {
        if (FindCycleRef(sheet, find_pos, ref_pos)) {
            return true; // Нашли в цепочке зависимостей
        }
    }

    return false; // Не нашли ни в прямых ссылках, ни в цепочке зависимостей
}

}//namespace cell_utilites

class Cell::Impl {
public:
    virtual ~Impl() = default;
    virtual Value GetValue() const = 0;
    virtual std::string GetText() const = 0;
};

class Cell::EmptyImpl : public Impl {
public:
    EmptyImpl() = default;
    Value GetValue() const override {
        return "";
    }
    std::string GetText() const override {
        return "";
    }
};

class Cell::TextImpl : public Impl {
public:
    explicit TextImpl(std::string text): text_(text){}
    Value GetValue() const override {
        if (text_[0] == ESCAPE_SIGN) {
            return text_.substr(1);
        }
        return text_;
    }
    std::string GetText() const override {
        return text_;
    }
private:
    std::string text_;
};

class Cell::FormulaImpl : public Impl{
public:
    explicit FormulaImpl(std::string text, Sheet& sheet): formula_(ParseFormula(std::move(text))), sheet_(sheet){

    }
    Value GetValue() const override {
        auto result = formula_->Evaluate(sheet_);
        if (std::holds_alternative<double>(result)) {
            return std::get<double>(result);
        } else {
            return std::get<FormulaError>(result);
        }
    }

    std::string GetText() const override{
        return FORMULA_SIGN + formula_->GetExpression();
    }

    std::vector<Position> GetReferencedCells() const {
        return formula_->GetReferencedCells();
    }

private:
    std::unique_ptr<FormulaInterface> formula_;
    Sheet& sheet_;
};

//-----Cell-----

Cell::Cell(Sheet& sheet):sheet_(sheet), impl_(std::make_unique<EmptyImpl>(EmptyImpl())){

}

Cell::~Cell() {}

void Cell::Set(std::string text) {
    if (text.empty()) {
        Clear();
        return;
    }
    if (text[0] == ESCAPE_SIGN) {
        impl_ = std::make_unique<TextImpl>(text);
        referenced_cells_.clear();
        return;
    } else if ((text[0] == FORMULA_SIGN && text.size() > 1)) {
        impl_ = std::make_unique<FormulaImpl>(text.substr(1), sheet_);
        auto* formula_impl = static_cast<Cell::FormulaImpl*>(impl_.get());
        referenced_cells_ = formula_impl->GetReferencedCells();
        return;
    }
    impl_ = std::make_unique<TextImpl>(text);
    referenced_cells_.clear();
}

void Cell::Clear() {
    impl_ = std::make_unique<EmptyImpl>(EmptyImpl());
    referenced_cells_.clear();
    cached_value_.reset();
}

Cell::Value Cell::GetValue() const {
    if (!cached_value_.has_value()) {
        cached_value_ = impl_->GetValue();
    }
    return cached_value_.value();
}
std::string Cell::GetText() const {
    return impl_->GetText();
}

bool Cell::ValidateReferencedCells(Position pos, const std::vector<Position> &new_referenced_cells) const
{
    for (auto cell_pos: new_referenced_cells) {
        if (pos == cell_pos) {
            return false;
        }

        if (cell_utilites::FindCycleRef(sheet_, pos, cell_pos)) {
            return false;
        }
    }
    return true;
}

std::vector<Position> Cell::GetReferencedCells() const
{
    return referenced_cells_;
}

bool Cell::IsReferenced() const
{
    return !referenced_cells_.empty();
}

std::unordered_set<Position, PositionHash> &Cell::GetDependentOnThisCell()
{
    return dependent_on_me_;
}

const std::unordered_set<Position, PositionHash> &Cell::GetDependentOnThisCell() const
{
    return dependent_on_me_;
}

void Cell::CachedValueReset()
{
    cached_value_.reset();
}
