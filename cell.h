#pragma once
#include "formula.h"
#include <unordered_set>
#include <optional>

class Sheet;
struct PositionHash {
    size_t operator()(const Position& pos) const {
        return std::hash<int>()(pos.row) ^ (std::hash<int>()(pos.col) << 1);
    }
};

class Cell : public CellInterface {
public:
    Cell(Sheet& sheet);
    ~Cell();

    void Set(std::string text);
    void Clear();

    Value GetValue() const override;
    std::string GetText() const override;

    bool ValidateReferencedCells(Position pos, const std::vector<Position>& new_referenced_cells) const;
    std::vector<Position> GetReferencedCells() const override;
    bool IsReferenced() const;
    std::unordered_set<Position, PositionHash>& GetDependentOnThisCell();
    const std::unordered_set<Position, PositionHash>& GetDependentOnThisCell() const;
    void CachedValueReset();
private:
    class Impl;
    class EmptyImpl;
    class TextImpl;
    class FormulaImpl;

    Sheet& sheet_;
    std::vector<Position> referenced_cells_;//Вектор адресов ячеек на которые ссылается эта ячейка
    std::unordered_set<Position, PositionHash> dependent_on_me_;//множество адресов ячеек, которые ссылаются на эту ячейку
    std::unique_ptr<Impl> impl_;
    mutable std::optional<Value> cached_value_;
};
