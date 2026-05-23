#pragma once

#include "cell.h"
#include "common.h"

#include <functional>
#include <unordered_map>

class Sheet : public SheetInterface {
public:
    ~Sheet();

    void SetCell(Position pos, std::string text) override;

    const CellInterface* GetCell(Position pos) const override;
    CellInterface* GetCell(Position pos) override;

    void ClearCell(Position pos) override;

    Size GetPrintableSize() const override;

    void PrintValues(std::ostream& output) const override;
    void PrintTexts(std::ostream& output) const override;

private:
    std::unordered_map<Position, std::unique_ptr<Cell>, PositionHash> cells_;
    Size print_size_;

    void NewPrintSize();
    void PrintValue(std::ostream& output, const Cell::Value& value) const;
    void ResetCachedValue(Cell* cell);
    void DeleteCellFromDepOnMe(Cell* cell, Position pos);
    void SetCellPosInDepOnMe(Cell* cell, Position pos);
};
