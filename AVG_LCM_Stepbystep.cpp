#include <iostream>
#include <vector>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

using namespace std;

// ---------- helper formatting ----------
string num(double v) {
    ostringstream os;
    os << fixed << setprecision(2) << v;
    return os.str();
}

void cell(const string &s, int w = 13) {
    cout << setw(w) << s;
}

void line(int w) {
    cout << string(w, '-') << "\n";
}

int main() {
    // ================= INPUT MANUAL =================
    int n, m;
    double a = 2.0;

    cout << "Jumlah sumber (n): ";
    cin >> n;
    cout << "Jumlah tujuan (m): ";
    cin >> m;

    vector<vector<pair<int, bool>>> cost(
        n, vector<pair<int, bool>>(m, {0, true}));
    vector<vector<int>> alloc(n, vector<int>(m, 0));
    vector<int> supply(n), demand(m);

    cout << "\nMasukkan matriks cost:\n";
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            cin >> cost[i][j].first;

    cout << "\nMasukkan supply:\n";
    for (int i = 0; i < n; i++) cin >> supply[i];

    cout << "\nMasukkan demand:\n";
    for (int j = 0; j < m; j++) cin >> demand[j];

    cout << "\nAlpha (default 2.0): ";
    cin >> a;

    int sumsupply = 0, sumdemand = 0;
    for (int s : supply) sumsupply += s;
    for (int d : demand) sumdemand += d;

    if (sumdemand != sumsupply) {
        cout << "imbalance";
        return 0;
    }
    cout << "Balance (total = " << sumsupply << ", alpha = " << a << ")\n";

    // ================= AVG-LCM =================
    vector<double> avgrow(n, 0), avgcol(m, 0);
    vector<bool> rowOn(n), colOn(m);
    double totalCost = 0;
    int iterations;
    const int W = 13 * (m + 3) + 6;  // lebar garis

    for (iterations = 1;; iterations++) {

        // ---- avg setiap row ----
        for (int i = 0; i < n; i++) {
            double sum = 0; int count = 0;
            for (int j = 0; j < m; j++)
                if (cost[i][j].second) { sum += cost[i][j].first; count++; }
            rowOn[i] = count > 0;
            avgrow[i] = count > 0 ? sum / count : 0;
        }
        // ---- avg setiap column ----
        for (int j = 0; j < m; j++) {
            double sum = 0; int count = 0;
            for (int i = 0; i < n; i++)
                if (cost[i][j].second) { sum += cost[i][j].first; count++; }
            colOn[j] = count > 0;
            avgcol[j] = count > 0 ? sum / count : 0;
        }

        // ---- hitung score: c - a * ((avgrow + avgcol) / 2) ----
        vector<vector<double>> score(n, vector<double>(m, 0));
        double minscore = DBL_MAX;
        pair<int, int> coor = {-1, -1};

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                if (!cost[i][j].second) continue;

                double sc = cost[i][j].first - a * ((avgrow[i] + avgcol[j]) / 2);
                score[i][j] = sc;

                if (coor.first == -1 || sc < minscore - 1e-9) {
                    minscore = sc;
                    coor = {i, j};
                } else if (fabs(sc - minscore) <= 1e-9) {
                    int cNew = cost[i][j].first;
                    int cOld = cost[coor.first][coor.second].first;
                    if (cNew < cOld) {
                        coor = {i, j};                 // score sama -> cost terkecil
                    } else if (cNew == cOld) {
                        int alocNew = min(supply[i], demand[j]);
                        int alocOld = min(supply[coor.first], demand[coor.second]);
                        if (alocNew > alocOld) coor = {i, j};  // cost sama -> alokasi terbesar
                        // alokasi sama -> index terkecil (sudah otomatis, scan row-major)
                    }
                }
            }
        }

        int r = coor.first, c = coor.second;
        int aloc = min(supply[r], demand[c]);

        // ================= PRINT ITERASI =================
        cout << "\n";
        line(W);
        cout << "ITERASI " << iterations << "\n";
        line(W);

        // --- tabel cost ---
        cout << "[Tabel cost]\n";
        cell("");
        for (int j = 0; j < m; j++) cell("D" + to_string(j + 1));
        cell("Supply");
        cell("Avg baris");
        cout << "\n";

        for (int i = 0; i < n; i++) {
            cell("S" + to_string(i + 1), 13);
            for (int j = 0; j < m; j++) {
                string s = to_string(cost[i][j].first);
                if (alloc[i][j] > 0) s += " (" + to_string(alloc[i][j]) + ")";
                if (i == r && j == c) s = "[" + s + "]";   // sel terpilih
                cell(s);
            }
            cell(to_string(supply[i]));
            cell(rowOn[i] ? num(avgrow[i]) : "-");
            cout << "\n";
        }
        cell("Demand");
        for (int j = 0; j < m; j++) cell(to_string(demand[j]));
        cout << "\n";
        cell("Avg kolom");
        for (int j = 0; j < m; j++) cell(colOn[j] ? num(avgcol[j]) : "-");
        cout << "\n";

        // --- tabel score ---
        cout << "\n[Score = C - alpha * ((avgBaris + avgKolom) / 2)]\n";
        cell("");
        for (int j = 0; j < m; j++) cell("D" + to_string(j + 1));
        cout << "\n";
        for (int i = 0; i < n; i++) {
            cell("S" + to_string(i + 1));
            for (int j = 0; j < m; j++) {
                if (!cost[i][j].second) { cell("-"); continue; }
                string s = num(score[i][j]);
                if (i == r && j == c) s = "[" + s + "]";
                cell(s);
            }
            cout << "\n";
        }

        // --- keputusan ---
        cout << "\nAmbil yg terkecil = (" << r + 1 << ", " << c + 1 << ") = "
             << num(minscore) << "\n";
        cout << "x = min(" << supply[r] << ", " << demand[c] << ") = " << aloc
             << " -> alokasi " << aloc << " ke (" << r + 1 << ", " << c + 1 << ")\n";

        totalCost += (double)aloc * cost[r][c].first;
        alloc[r][c] += aloc;
        cout << "Biaya iterasi ini: " << aloc << " x " << cost[r][c].first
             << " = " << aloc * cost[r][c].first << "\n";
        cout << "Total cost sementara: " << totalCost << "\n";

        // ================= UPDATE =================
        supply[r] -= aloc;  sumsupply -= aloc;
        demand[c] -= aloc;  sumdemand -= aloc;

        if (supply[r] == 0) {
            cout << "-> Baris S" << r + 1 << " habis (dicoret)\n";
            for (int j = 0; j < m; j++) cost[r][j].second = false;
        }
        if (demand[c] == 0) {
            cout << "-> Kolom D" << c + 1 << " terpenuhi (dicoret)\n";
            for (int i = 0; i < n; i++) cost[i][c].second = false;
        }

        if (sumsupply == 0 && sumdemand == 0) break;
    }

    // ================= FINAL =================
    cout << "\n";
    line(W);
    cout << "FINAL\n";
    line(W);
    cell("");
    for (int j = 0; j < m; j++) cell("D" + to_string(j + 1));
    cell("Supply");
    cout << "\n";
    for (int i = 0; i < n; i++) {
        cell("S" + to_string(i + 1));
        for (int j = 0; j < m; j++) {
            string s = to_string(cost[i][j].first);
            if (alloc[i][j] > 0) s += " (" + to_string(alloc[i][j]) + ")";
            cell(s);
        }
        cell(to_string(supply[i]));
        cout << "\n";
    }
    cell("Demand");
    for (int j = 0; j < m; j++) cell(to_string(demand[j]));
    cout << "\n";

    cout << "\n-------RESULT-------\n";
    cout << "Total cost: " << totalCost << "\n";
    cout << "Iterations: " << iterations << "\n";
    return 0;
}