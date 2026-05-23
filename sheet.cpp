#include "sheet.h"

#include "cell.h"
#include "common.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>

using namespace std::literals;

const std::string TAB_G = "\t";
const std::string EMPTY_STR_G = "";
const char NEW_LINE_G = '\n';

Sheet::~Sheet() {}

void Sheet::SetCell(Position pos, std::string text) {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Uncorrect position in SetCell");
    }
    if (cells_[pos] != nullptr) {
        if (cells_[pos]->GetText() == text) {
            return;
        }
        Cell new_cell(*this);
        new_cell.Set(text);
        if (!new_cell.ValidateReferencedCells(pos, new_cell.GetReferencedCells())) {
            throw CircularDependencyException("");
        }
        ResetCachedValue(cells_[pos].get());
        DeleteCellFromDepOnMe(cells_[pos].get(), pos);
        cells_[pos]->Set(text);
    } else {
        cells_[pos] = std::make_unique<Cell>(*this);
        cells_[pos]->Set(text);
        if (!cells_[pos]->ValidateReferencedCells(pos, cells_[pos]->GetReferencedCells())) {
            cells_.erase(pos);
            throw CircularDependencyException("");
        }
    }
    SetCellPosInDepOnMe(cells_[pos].get(), pos);
    print_size_.rows = std::max(print_size_.rows, pos.row + 1);
    print_size_.cols = std::max(print_size_.cols, pos.col + 1);
}

const CellInterface* Sheet::GetCell(Position pos) const {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Uncorrect position in GetCell");
    }
    try{
        return cells_.at(pos).get();
    } catch (...) {
        return nullptr;
    }
}
CellInterface* Sheet::GetCell(Position pos) {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Uncorrect position in GetCell");
    }
    try{
        return cells_.at(pos).get();
    } catch (...) {
        return nullptr;
    }
}

void Sheet::ClearCell(Position pos) {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Uncorrect position in ClearCell");
    }

    try{
        if (cells_.at(pos) != nullptr) {
            if (cells_.at(pos)->GetDependentOnThisCell().empty()) {
                cells_.erase(pos);
            } else {
                cells_.at(pos)->Clear();
            }
        }
    } catch(...) {
        return;
    }

    if (print_size_.rows == (pos.row + 1) || print_size_.cols == (pos.col + 1)) {
        NewPrintSize();
    }
}

Size Sheet::GetPrintableSize() const {
    return print_size_;
}

void Sheet::PrintValues(std::ostream& output) const {
    for (int row = 0; row < print_size_.rows; ++row) {
        for (int col = 0; col < print_size_.cols; ++col) {
            Position pos{row, col};
            try{
                auto val = cells_.at(pos)->GetValue();
                PrintValue(output, val);
            } catch (...) {
                output << EMPTY_STR_G;
            }
            output << (col != print_size_.cols - 1 ? TAB_G : EMPTY_STR_G);
        }
        output << NEW_LINE_G;
    }
}
void Sheet::PrintTexts(std::ostream& output) const {
    for (int row = 0; row < print_size_.rows; ++row) {
        for (int col = 0; col < print_size_.cols; ++col) {
            Position pos{row, col};
            try {
                output << cells_.at(pos)->GetText();
            } catch (...) {
                output << EMPTY_STR_G;
            }
            output << (col != print_size_.cols - 1 ? TAB_G : EMPTY_STR_G);
        }
        output << NEW_LINE_G;
    }
}

void Sheet::NewPrintSize()
{
    print_size_.rows = 0;
    print_size_.cols = 0;
    for (auto& val: cells_) {
        if (val.second->GetText() != EMPTY_STR_G) {
            print_size_.rows = std::max(print_size_.rows, val.first.row + 1);
            print_size_.cols = std::max(print_size_.cols, val.first.col + 1);
        }
    }
}

void Sheet::PrintValue(std::ostream &output, const CellInterface::Value &value) const
{
    if (std::holds_alternative<std::string>(value)) {
        output << std::get<std::string>(value);
    } else if (std::holds_alternative<double>(value)) {
        output << std::get<double>(value);
    } else {
        output << std::get<FormulaError>(value);
    }
}

void Sheet::ResetCachedValue(Cell *cell)
{
    cell->CachedValueReset();
    for (auto pos: cell->GetDependentOnThisCell()) {
        ResetCachedValue(cells_[pos].get());
    }
}

void Sheet::DeleteCellFromDepOnMe(Cell* cell, Position pos)
{
    for (auto dep_pos: cell->GetReferencedCells()) {
        cells_[dep_pos]->GetDependentOnThisCell().erase(pos);
    }
}

void Sheet::SetCellPosInDepOnMe(Cell *cell, Position pos)
{
    for (auto dep_pos: cell->GetReferencedCells()) {
        if (!pos.IsValid()) {
            throw InvalidPositionException("Uncorrect position in SetCellPosInDepOnMe");
        }
        if (cells_[dep_pos] == nullptr) {
            cells_[dep_pos] = std::make_unique<Cell>(*this);
        }
        cells_[dep_pos]->GetDependentOnThisCell().insert(pos);
    }
}

std::unique_ptr<SheetInterface> CreateSheet() {
    return std::make_unique<Sheet>();
}
