#include <iostream>
#include <string>
#include <set>
#include <algorithm>
#include <cctype>
#include <limits>
#include <cstdlib>

using namespace std;

// ============================================================================
// CLASS: Cell
// Manages single cell state and Four-Layer Hint System
// ============================================================================
class Cell {
private:
    int value;
    bool isFixed;
    int rowIndex;
    int colIndex;
    int boxIndex;
    set<int> colHints;
    set<int> rowHints;
    set<int> boxHints;
    set<int> consolidatedHints;

public:
    Cell(int row = 0, int col = 0)
        : value(0), isFixed(false), rowIndex(row), colIndex(col) {
        boxIndex = calculateBoxIndex(row, col);
        colHints.clear();
        rowHints.clear();
        boxHints.clear();
        consolidatedHints.clear();
    }

    int getValue() const { return value; }
    bool getIsFixed() const { return isFixed; }
    int getRowIndex() const { return rowIndex; }
    int getColIndex() const { return colIndex; }
    int getBoxIndex() const { return boxIndex; }
    set<int> getColHints() const { return colHints; }
    set<int> getRowHints() const { return rowHints; }
    set<int> getBoxHints() const { return boxHints; }
    set<int> getConsolidatedHints() const { return consolidatedHints; }
    bool isEmpty() const { return value == 0; }

    bool setValue(int newValue) {
        if (newValue < 0 || newValue > 9) return false;
        if (isFixed && newValue != 0) return false;
        value = newValue;
        if (value != 0) {
            clearHints();
        }
        return true;
    }

    void setFixed(bool fixed) { isFixed = fixed; }

    void setPosition(int row, int col) {
        rowIndex = row;
        colIndex = col;
        boxIndex = calculateBoxIndex(row, col);
    }

    void setColHints(const set<int>& hints) { colHints = hints; }
    void setRowHints(const set<int>& hints) { rowHints = hints; }
    void setBoxHints(const set<int>& hints) { boxHints = hints; }

    void clearHints() {
        colHints.clear();
        rowHints.clear();
        boxHints.clear();
        consolidatedHints.clear();
    }

    void refreshConsolidatedHints() {
        consolidatedHints.clear();
        for (int num = 1; num <= 9; ++num) {
            bool inCol = colHints.find(num) != colHints.end();
            bool inRow = rowHints.find(num) != rowHints.end();
            bool inBox = boxHints.find(num) != boxHints.end();
            if (inCol && inRow && inBox) {
                consolidatedHints.insert(num);
            }
        }
    }

    string getCoordinate() const {
        char colLetter = 'A' + colIndex;
        return string(1, colLetter) + to_string(rowIndex + 1);
    }

    string hintsToString(const set<int>& hints) const {
        if (hints.empty()) return "None";
        string result;
        for (int num : hints) {
            result += to_string(num) + " ";
        }
        if (!result.empty()) result.pop_back();
        return result;
    }

    void displayAllHints() const {
        cout << "\n  ========================================" << endl;
        cout << "  Cell " << getCoordinate() << " (Value: "
             << (value == 0 ? "Empty" : to_string(value)) << ")" << endl;
        cout << "  ========================================" << endl;
        cout << "  Column Hints:     " << hintsToString(colHints) << endl;
        cout << "  Row Hints:        " << hintsToString(rowHints) << endl;
        cout << "  Box Hints:        " << hintsToString(boxHints) << endl;
        cout << "  Consolidated:     " << hintsToString(consolidatedHints) << endl;
        cout << "  ========================================" << endl;
    }

    static int calculateBoxIndex(int row, int col) {
        return (row / 3) * 3 + (col / 3);
    }
};

// ============================================================================
// CLASS: SudokuBoard
// Manages 9x9 grid, address translations, reactive puzzle engine
// ============================================================================
class SudokuBoard {
private:
    Cell* grid[9][9];
    Cell* originalGrid[9][9];

    void reactiveUpdate(int row, int col) {
        recalculateRowHints(row);
        recalculateColumnHints(col);
        recalculateBoxHints(row, col);
    }

    void recalculateRowHints(int row) {
        set<int> missing = findMissingInRow(row);
        for (int c = 0; c < 9; ++c) {
            if (grid[row][c]->isEmpty()) {
                grid[row][c]->setRowHints(missing);
                grid[row][c]->refreshConsolidatedHints();
            }
        }
    }

    void recalculateColumnHints(int col) {
        set<int> missing = findMissingInColumn(col);
        for (int r = 0; r < 9; ++r) {
            if (grid[r][col]->isEmpty()) {
                grid[r][col]->setColHints(missing);
                grid[r][col]->refreshConsolidatedHints();
            }
        }
    }

    void recalculateBoxHints(int row, int col) {
        int boxIdx = Cell::calculateBoxIndex(row, col);
        int startRow, startCol;
        getBoxBounds(boxIdx, startRow, startCol);
        set<int> missing = findMissingInBox(startRow, startCol);
        for (int r = startRow; r < startRow + 3; ++r) {
            for (int c = startCol; c < startCol + 3; ++c) {
                if (grid[r][c]->isEmpty()) {
                    grid[r][c]->setBoxHints(missing);
                    grid[r][c]->refreshConsolidatedHints();
                }
            }
        }
    }

    set<int> findMissingInRow(int row) const {
        set<int> all = {1,2,3,4,5,6,7,8,9};
        set<int> present;
        for (int c = 0; c < 9; ++c) {
            int val = grid[row][c]->getValue();
            if (val != 0) present.insert(val);
        }
        set<int> missing;
        set_difference(all.begin(), all.end(), present.begin(), present.end(),
                       inserter(missing, missing.begin()));
        return missing;
    }

    set<int> findMissingInColumn(int col) const {
        set<int> all = {1,2,3,4,5,6,7,8,9};
        set<int> present;
        for (int r = 0; r < 9; ++r) {
            int val = grid[r][col]->getValue();
            if (val != 0) present.insert(val);
        }
        set<int> missing;
        set_difference(all.begin(), all.end(), present.begin(), present.end(),
                       inserter(missing, missing.begin()));
        return missing;
    }

    set<int> findMissingInBox(int boxRow, int boxCol) const {
        set<int> all = {1,2,3,4,5,6,7,8,9};
        set<int> present;
        for (int r = boxRow; r < boxRow + 3; ++r) {
            for (int c = boxCol; c < boxCol + 3; ++c) {
                int val = grid[r][c]->getValue();
                if (val != 0) present.insert(val);
            }
        }
        set<int> missing;
        set_difference(all.begin(), all.end(), present.begin(), present.end(),
                       inserter(missing, missing.begin()));
        return missing;
    }

    void getBoxBounds(int boxIndex, int& startRow, int& startCol) const {
        startRow = (boxIndex / 3) * 3;
        startCol = (boxIndex % 3) * 3;
    }

    void fullBoardRecalculation() {
        for (int r = 0; r < 9; ++r) {
            set<int> missing = findMissingInRow(r);
            for (int c = 0; c < 9; ++c) {
                if (grid[r][c]->isEmpty()) {
                    grid[r][c]->setRowHints(missing);
                }
            }
        }
        for (int c = 0; c < 9; ++c) {
            set<int> missing = findMissingInColumn(c);
            for (int r = 0; r < 9; ++r) {
                if (grid[r][c]->isEmpty()) {
                    grid[r][c]->setColHints(missing);
                }
            }
        }
        for (int b = 0; b < 9; ++b) {
            int startRow, startCol;
            getBoxBounds(b, startRow, startCol);
            set<int> missing = findMissingInBox(startRow, startCol);
            for (int r = startRow; r < startRow + 3; ++r) {
                for (int c = startCol; c < startCol + 3; ++c) {
                    if (grid[r][c]->isEmpty()) {
                        grid[r][c]->setBoxHints(missing);
                    }
                }
            }
        }
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (grid[r][c]->isEmpty()) {
                    grid[r][c]->refreshConsolidatedHints();
                }
            }
        }
    }

    void deleteGrid(Cell* target[9][9]) {
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (target[r][c] != nullptr) {
                    delete target[r][c];
                    target[r][c] = nullptr;
                }
            }
        }
    }

public:
    SudokuBoard() {
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                grid[r][c] = new Cell(r, c);
                originalGrid[r][c] = nullptr;
            }
        }
    }

    ~SudokuBoard() {
        deleteGrid(grid);
        deleteGrid(originalGrid);
    }

    void loadPuzzle(const int puzzle[9][9]) {
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                grid[r][c]->setValue(puzzle[r][c]);
                grid[r][c]->setFixed(puzzle[r][c] != 0);
            }
        }
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (originalGrid[r][c] != nullptr) delete originalGrid[r][c];
                originalGrid[r][c] = new Cell(r, c);
                originalGrid[r][c]->setValue(puzzle[r][c]);
                originalGrid[r][c]->setFixed(puzzle[r][c] != 0);
            }
        }
        fullBoardRecalculation();
    }

    void resetPuzzle() {
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                grid[r][c]->setValue(originalGrid[r][c]->getValue());
                grid[r][c]->setFixed(originalGrid[r][c]->getIsFixed());
                grid[r][c]->clearHints();
            }
        }
        fullBoardRecalculation();
    }

    void displayBoard() const {
        cout << "\n    A B C   D E F   G H I" << endl;
        cout << "  +-------+-------+-------+" << endl;
        for (int r = 0; r < 9; ++r) {
            cout << (r + 1) << " | ";
            for (int c = 0; c < 9; ++c) {
                int val = grid[r][c]->getValue();
                if (val == 0) {
                    cout << ". ";
                } else {
                    cout << val << " ";
                }
                if (c == 2 || c == 5) cout << "| ";
            }
            cout << "|" << endl;
            if (r == 2 || r == 5) {
                cout << "  +-------+-------+-------+" << endl;
            }
        }
        cout << "  +-------+-------+-------+" << endl;
    }

    static bool translateAddress(const string& address, int& row, int& col) {
        if (address.length() < 2 || address.length() > 3) return false;
        char colChar = toupper(address[0]);
        if (colChar < 'A' || colChar > 'I') return false;
        col = colChar - 'A';
        string rowStr = address.substr(1);
        try {
            row = stoi(rowStr) - 1;
            if (row < 0 || row > 8) return false;
        } catch (...) {
            return false;
        }
        return true;
    }

    static string translateToAddress(int row, int col) {
        char colLetter = 'A' + col;
        return string(1, colLetter) + to_string(row + 1);
    }

    Cell* getCell(int row, int col) const {
        if (row < 0 || row > 8 || col < 0 || col > 8) return nullptr;
        return grid[row][col];
    }

    Cell* getCell(const string& address) const {
        int row, col;
        if (!translateAddress(address, row, col)) return nullptr;
        return getCell(row, col);
    }

    bool validateAnswer(int row, int col, int answer) const {
        Cell* cell = getCell(row, col);
        if (cell == nullptr) return false;
        if (!cell->isEmpty()) return false;
        set<int> consolidated = cell->getConsolidatedHints();
        return consolidated.find(answer) != consolidated.end();
    }

    bool assignValue(int row, int col, int value) {
        Cell* cell = getCell(row, col);
        if (cell == nullptr) return false;
        if (cell->getIsFixed()) return false;
        if (!cell->isEmpty()) return false;
        if (value < 1 || value > 9) return false;
        if (!validateAnswer(row, col, value)) return false;
        cell->setValue(value);
        reactiveUpdate(row, col);
        return true;
    }

    bool isPuzzleComplete() const {
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (grid[r][c]->isEmpty()) return false;
            }
        }
        return true;
    }

    bool isPuzzleValid() const {
        for (int r = 0; r < 9; ++r) {
            set<int> seen;
            for (int c = 0; c < 9; ++c) {
                int val = grid[r][c]->getValue();
                if (val != 0) {
                    if (seen.find(val) != seen.end()) return false;
                    seen.insert(val);
                }
            }
        }
        for (int c = 0; c < 9; ++c) {
            set<int> seen;
            for (int r = 0; r < 9; ++r) {
                int val = grid[r][c]->getValue();
                if (val != 0) {
                    if (seen.find(val) != seen.end()) return false;
                    seen.insert(val);
                }
            }
        }
        for (int b = 0; b < 9; ++b) {
            set<int> seen;
            int startRow, startCol;
            getBoxBounds(b, startRow, startCol);
            for (int r = startRow; r < startRow + 3; ++r) {
                for (int c = startCol; c < startCol + 3; ++c) {
                    int val = grid[r][c]->getValue();
                    if (val != 0) {
                        if (seen.find(val) != seen.end()) return false;
                        seen.insert(val);
                    }
                }
            }
        }
        return true;
    }

    void displayCellHints(int row, int col) const {
        Cell* cell = getCell(row, col);
        if (cell != nullptr) {
            cell->displayAllHints();
        }
    }

    void displayCellHints(const string& address) const {
        int row, col;
        if (translateAddress(address, row, col)) {
            displayCellHints(row, col);
        } else {
            cout << "Invalid address format. Use format like A1, D4, I9." << endl;
        }
    }
};

// ============================================================================
// CLASS: GameManager
// Handles game loop, menus, and user interactions
// ============================================================================
class GameManager {
private:
    SudokuBoard board;
    bool isRunning;

    void displayTitle() const {
        cout << "============================================" << endl;
        cout << "     SUDOKU PUZZLE ANALYZER (OOP)           " << endl;
        cout << "     Reactive State Management Engine       " << endl;
        cout << "============================================" << endl;
    }

    void displayMainMenu() const {
        cout << "\n  ============ MAIN MENU ============" << endl;
        cout << "  [1] Provide an answer for a cell" << endl;
        cout << "  [2] Check a cell (show 4 hint arrays)" << endl;
        cout << "  [3] Reset the Puzzle" << endl;
        cout << "  [4] Exit the application" << endl;
        cout << "  ===================================" << endl;
    }

    string getCellAddress() const {
        string address;
        cout << "  Enter cell address (e.g., A1, D4, I9): ";
        cin >> address;
        return address;
    }

    int getNumberInput(const string& prompt) const {
        int input;
        cout << prompt;
        while (!(cin >> input)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input. " << prompt;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return input;
    }

    void waitForEnter() const {
        cout << "\n  Press Enter to continue...";
        cin.get();
    }

    void clearScreen() const {
        #ifdef _WIN32
            system("cls");
        #else
            system("clear");
        #endif
    }

    void handleProvideAnswer() {
        clearScreen();
        displayTitle();
        board.displayBoard();

        cout << "\n  --- PROVIDE AN ANSWER ---" << endl;
        string address = getCellAddress();

        int row, col;
        if (!SudokuBoard::translateAddress(address, row, col)) {
            cout << "\n  Invalid address format." << endl;
            waitForEnter();
            return;
        }

        Cell* cell = board.getCell(row, col);
        if (cell == nullptr) {
            cout << "\n  Cell not found." << endl;
            waitForEnter();
            return;
        }

        if (cell->getIsFixed()) {
            cout << "\n  Cell " << address << " is part of the original puzzle and cannot be changed." << endl;
            waitForEnter();
            return;
        }

        if (!cell->isEmpty()) {
            cout << "\n  Cell " << address << " already contains " << cell->getValue() << "." << endl;
            waitForEnter();
            return;
        }

        cout << "\n  Current hints for " << address << ":" << endl;
        board.displayCellHints(row, col);

        int answer = getNumberInput("\n  Enter your answer (1-9): ");
        if (answer < 1 || answer > 9) {
            cout << "\n  Invalid number. Must be 1-9." << endl;
            waitForEnter();
            return;
        }

        if (!board.validateAnswer(row, col, answer)) {
            cout << "\n  *** INVALID ANSWER ***" << endl;
            cout << "  " << answer << " is not in the Consolidated Hints for " << address << "." << endl;
            cout << "  Valid options: " << cell->hintsToString(cell->getConsolidatedHints()) << endl;
            waitForEnter();
            return;
        }

        if (board.assignValue(row, col, answer)) {
            cout << "\n  *** SUCCESS! ***" << endl;
            cout << "  " << answer << " placed in " << address << "." << endl;
            cout << "  Reactive update triggered for affected row, column, and box." << endl;
        } else {
            cout << "\n  Failed to assign value." << endl;
        }

        waitForEnter();
    }

    void handleCheckCell() {
        clearScreen();
        displayTitle();
        board.displayBoard();

        cout << "\n  --- CHECK CELL HINTS ---" << endl;
        string address = getCellAddress();

        int row, col;
        if (!SudokuBoard::translateAddress(address, row, col)) {
            cout << "\n  Invalid address format." << endl;
            waitForEnter();
            return;
        }

        Cell* cell = board.getCell(row, col);
        if (cell == nullptr) {
            cout << "\n  Cell not found." << endl;
            waitForEnter();
            return;
        }

        cell->displayAllHints();
        waitForEnter();
    }

    void handleResetPuzzle() {
        clearScreen();
        displayTitle();

        cout << "\n  --- RESET PUZZLE ---" << endl;
        cout << "  Are you sure you want to reset? All progress will be lost." << endl;
        cout << "  [1] Yes, reset" << endl;
        cout << "  [2] No, cancel" << endl;

        int confirm = getNumberInput("  Choice: ");
        if (confirm == 1) {
            board.resetPuzzle();
            cout << "\n  Puzzle reset to original state." << endl;
            cout << "  Full-board hint recalculation completed." << endl;
        } else {
            cout << "\n  Reset cancelled." << endl;
        }

        waitForEnter();
    }

    void handleExit() {
        clearScreen();
        displayTitle();
        cout << "\n  Thank you for using Sudoku Puzzle Analyzer!" << endl;
        cout << "  Goodbye!\n" << endl;
        isRunning = false;
    }

public:
    GameManager() : isRunning(true) {}

    void initialize(const int puzzle[9][9]) {
        clearScreen();
        displayTitle();
        board.loadPuzzle(puzzle);
        cout << "\n  Puzzle loaded successfully!" << endl;
        waitForEnter();
    }

    void run() {
        while (isRunning) {
            clearScreen();
            displayTitle();
            board.displayBoard();

            if (board.isPuzzleComplete()) {
                cout << "\n  *** CONGRATULATIONS! Puzzle completed! ***" << endl;
                if (board.isPuzzleValid()) {
                    cout << "  *** The solution is VALID! ***" << endl;
                } else {
                    cout << "  *** Warning: The solution has conflicts. ***" << endl;
                }
            }

            displayMainMenu();

            int choice = getNumberInput("  Enter your choice: ");

            switch (choice) {
                case 1: handleProvideAnswer(); break;
                case 2: handleCheckCell(); break;
                case 3: handleResetPuzzle(); break;
                case 4: handleExit(); break;
                default:
                    cout << "\n  Invalid choice. Please try again." << endl;
                    waitForEnter();
            }
        }
    }
};

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    const int samplePuzzle[9][9] = {
        {5, 3, 0,  0, 7, 0,  0, 0, 0},
        {6, 0, 0,  1, 9, 5,  0, 0, 0},
        {0, 9, 8,  0, 0, 0,  0, 6, 0},
        {8, 0, 0,  0, 6, 0,  0, 0, 3},
        {4, 0, 0,  8, 0, 3,  0, 0, 1},
        {7, 0, 0,  0, 2, 0,  0, 0, 6},
        {0, 6, 0,  0, 0, 0,  2, 8, 0},
        {0, 0, 0,  4, 1, 9,  0, 0, 5},
        {0, 0, 0,  0, 8, 0,  0, 7, 9}
    };

    GameManager game;
    game.initialize(samplePuzzle);
    game.run();

    return 0;
}
