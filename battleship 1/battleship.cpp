#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <random>
#include <conio.h> // for arrow keys and getch()
using namespace std;

struct Coord { int r, c; };

struct Ship {
    string name;
    int length;
    vector<Coord> pos;
    vector<bool> hits;
    bool isSunk() const {
        for (bool h : hits) if (!h) return false;
        return true;
    }
};

class Board {
public:
    int rows = 8, cols = 8;
    vector<vector<char>> grid;
    vector<Ship> ships;

    Board() {
        grid.assign(rows, vector<char>(cols, ' '));
    }

    bool inBounds(int r, int c) {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    bool canPlace(int r, int c, int dr, int dc, int len) {
        for (int i = 0; i < len; i++) {
            int rr = r + i * dr;
            int cc = c + i * dc;
            if (!inBounds(rr, cc)) return false;
            if (grid[rr][cc] == 'S') return false;
        }
        return true;
    }

    void placeShip(Ship s, int r, int c, int dr, int dc) {
        vector<Coord> p;
        for (int i = 0; i < s.length; i++) {
            int rr = r + i * dr;
            int cc = c + i * dc;
            grid[rr][cc] = 'S';
            p.push_back({ rr, cc });
        }
        s.pos = p;
        s.hits.assign(s.length, false);
        ships.push_back(s);
    }

    pair<bool, string> receiveHit(int r, int c) {
        if (grid[r][c] == 'S') {
            grid[r][c] = 'X';
            for (auto& s : ships) {
                for (int i = 0; i < s.pos.size(); i++) {
                    if (s.pos[i].r == r && s.pos[i].c == c) {
                        s.hits[i] = true;
                        if (s.isSunk()) return { true, s.name };
                        return { true, "" };
                    }
                }
            }
        }
        if (grid[r][c] == ' ') grid[r][c] = 'O';
        return { false, "" };
    }

    bool allSunk() {
        for (auto& s : ships)
            if (!s.isSunk()) return false;
        return true;
    }

    void show(bool reveal) {
        cout << "   ";
        for (int c = 0; c < cols; c++) cout << char('A' + c) << " ";
        cout << "\n";

        for (int r = 0; r < rows; r++) {
            cout << setw(2) << r + 1 << " ";
            for (int c = 0; c < cols; c++) {
                char ch = grid[r][c];
                if (!reveal && ch == 'S') ch = '.';
                if (ch == ' ') ch = '.';
                cout << ch << " ";
            }
            cout << "\n";
        }
    }
};

void computerPlace(Board& b, mt19937& rng, const vector<pair<string, int>>& ships) {
    uniform_int_distribution<int> R(0, 7), C(0, 7), D(0, 1);
    for (auto& s : ships) {
        Ship temp{ s.first, s.second };
        bool placed = false;
        while (!placed) {
            int r = R(rng), c = C(rng);
            int d = D(rng); // 0 horizontal, 1 vertical
            int dr = (d == 1), dc = (d == 0);

            if (b.canPlace(r, c, dr, dc, temp.length)) {
                b.placeShip(temp, r, c, dr, dc);
                placed = true;
            }
        }
    }
}

void drawPlacementBoard(Board& b, int cr, int cc, int dr, int dc, int len) {
    system("cls");

    cout << "Use arrow keys to move | R = rotate | Enter = place\n\n";

    cout << "   ";
    for (int c = 0; c < 8; c++) cout << char('A' + c) << " ";
    cout << endl;

    for (int r = 0; r < 8; r++) {
        cout << setw(2) << r + 1 << " ";
        for (int c = 0; c < 8; c++) {
            bool highlight = false;
            for (int i = 0; i < len; i++) {
                if (cr + dr * i == r && cc + dc * i == c)
                    highlight = true;
            }

            if (highlight) cout << "# ";
            else if (b.grid[r][c] == 'S') cout << "S ";
            else cout << ". ";
        }
        cout << endl;
    }
}

void playerPlace(Board& b, const vector<pair<string, int>>& ships) {
    for (auto& s : ships) {
        Ship temp{ s.first, s.second };

        int cr = 0, cc = 0; // cursor
        int dr = 0, dc = 1; // horizontal default

        while (true) {
            drawPlacementBoard(b, cr, cc, dr, dc, temp.length);
            cout << "\nPlacing: " << s.first << " (" << s.second << ")\n";

            int key = _getch();

            if (key == 224) { // arrow keys
                key = _getch();
                if (key == 72 && cr > 0) cr--;            // up
                if (key == 80 && cr < 7) cr++;            // down
                if (key == 75 && cc > 0) cc--;            // left
                if (key == 77 && cc < 7) cc++;            // right
            }
            else if (key == 'r' || key == 'R') {
                if (dr == 0) { dr = 1; dc = 0; } // rotate to vertical
                else { dr = 0; dc = 1; } // horizontal
            }
            else if (key == 13) { // ENTER
                if (b.canPlace(cr, cc, dr, dc, temp.length)) {
                    b.placeShip(temp, cr, cc, dr, dc);
                    break;
                }
            }
        }
    }
}

int main() {
    Board player, enemy;
    random_device rd;
    mt19937 rng(rd());

    vector<pair<string, int>> ships = {
        {"Carrier", 4},
        {"Battleship", 3},
        {"Cruiser", 3},
        {"Destroyer", 2}
    };

    cout << "=== BATTLESHIP ===\n\n";
    cout << "Place your ships using ARROW KEYS.\n";
    cout << "Press any key to start...";
    _getch();

    playerPlace(player, ships);
    computerPlace(enemy, rng, ships);

    system("cls");
    cout << "Your final board:\n";
    player.show(true);
    cout << "\nComputer hidden board:\n";
    enemy.show(false);

    cout << "\nGAME START!\n";

    uniform_int_distribution<int> R(0, 7), C(0, 7);
    vector<vector<bool>> tried(8, vector<bool>(8, false));

    bool playerTurn = true;

    while (true) {

        if (enemy.allSunk()) {
            cout << "\nYOU WIN!\n";
            break;
        }
        if (player.allSunk()) {
            cout << "\nYOU LOST!\n";
            break;
        }

        if (playerTurn) {
            enemy.show(false);
            cout << "\nYour Turn – Enter target (e.g. A5): ";

            string t;
            cin >> t;
            if (t.size() < 2) continue;

            char col = t[0];
            if (col >= 'a') col -= 32;
            int c = col - 'A';
            int r = stoi(t.substr(1)) - 1;
            if (r < 0 || r > 7 || c < 0 || c > 7) continue;

            auto res = enemy.receiveHit(r, c);

            if (res.first) {
                cout << "Hit!";
                if (!res.second.empty())
                    cout << " You sank the " << res.second << "!";
                cout << "\n";
                playerTurn = true;
            }
            else {
                cout << "Miss.\n";
                playerTurn = false;
            }
        }
        else {
            int r, c;
            do {
                r = R(rng);
                c = C(rng);
            } while (tried[r][c]);

            tried[r][c] = true;
            cout << "\nComputer fires at: " << char('A' + c) << r + 1 << "\n";

            auto res = player.receiveHit(r, c);
            if (res.first) {
                cout << "Computer HIT your ship!\n";
                playerTurn = false;
            }
            else {
                cout << "Computer missed.\n";
                playerTurn = true;
            }
        }
    }

    cout << "\nFinal player board:\n";
    player.show(true);
    cout << "\nFinal enemy board:\n";
    enemy.show(true);
}
