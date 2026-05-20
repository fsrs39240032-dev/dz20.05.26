#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>

using namespace std;

int main() {
    string graphFile = "/Users/arpimartirosyan/Desktop/gc_70_7";
    
    ifstream in(graphFile);
    if (!in) {
        cerr << "Файл не найден: " << graphFile << endl;
        return 1;
    }
    
    int V, E;
    in >> V >> E;
    
    cout << "Граф: " << V << " вершин, " << E << " рёбер\n";
    vector<pair<int,int>> edges(E);
    for (int i = 0; i < E; i++) {
        int u, v;
        in >> u >> v;
        edges[i] = {u, v};
    }
    in.close();

    
    cout << "| k | Время (с) | Результат |\n";
    cout << "|---|---|---|\n";
    
    bool found_min_colors = false;
    
    for (int k = 1; k <= V && !found_min_colors; k++) {
        ofstream cnf("temp.cnf");
        
        int nVars = V * k;
        int nClauses = V + V * k * (k - 1) / 2 + E * k;
        
        cnf << "p cnf " << nVars << " " << nClauses << "\n";
        
        for (int v = 0; v < V; v++) {
            for (int c = 0; c < k; c++) {
                cnf << (v * k + c + 1) << " ";
            }
            cnf << "0\n";
        }
        
        for (int v = 0; v < V; v++) {
            for (int c1 = 0; c1 < k; c1++) {
                for (int c2 = c1 + 1; c2 < k; c2++) {
                    cnf << "-" << (v * k + c1 + 1) << " -" << (v * k + c2 + 1) << " 0\n";
                }
            }
        }
        
        for (const auto& e : edges) {
            int u = e.first;
            int w = e.second;
            for (int c = 0; c < k; c++) {
                cnf << "-" << (u * k + c + 1) << " -" << (w * k + c + 1) << " 0\n";
            }
        }
        cnf.close();
        
        auto start = chrono::high_resolution_clock::now();
        string cmd = "/opt/homebrew/bin/minisat temp.cnf result.out > /dev/null 2>&1";
        system(cmd.c_str());
        auto end = chrono::high_resolution_clock::now();
        double elapsed = chrono::duration<double>(end - start).count();
        
        ifstream res("result.out");
        string line;
        getline(res, line);
        res.close();
        
        bool sat = (line.find("SAT") != string::npos);
        
        cout << "| " << k << " | " << fixed << setprecision(4) << elapsed << " | " << (sat ? "SAT" : "UNSAT") << " |\n";
        
        if (sat && !found_min_colors) {
            // Читаем раскраску
            ifstream res2("result.out");
            getline(res2, line); // SAT
            getline(res2, line);
            
            vector<int> coloring(V, -1);
            istringstream iss(line);
            int lit;
            while (iss >> lit) {
                if (lit > 0) {
                    int varIdx = lit - 1;
                    int vertex = varIdx / k;
                    int color = varIdx % k;
                    if (vertex < V && coloring[vertex] == -1) {
                        coloring[vertex] = color + 1;
                    }
                }
            }
            res2.close();
            
            bool valid = true;
            for (const auto& e : edges) {
                if (coloring[e.first] == coloring[e.second]) {
                    valid = false;
                }
            }
            
            if (valid) {
                cout << "\n✓ МИНИМАЛЬНОЕ КОЛИЧЕСТВО ЦВЕТОВ: " << k << "\n\n";
                for (int v = 0; v < V; v++) {
                    cout << "Вершина " << v << " -> цвет " << coloring[v] << "\n";
                }
                found_min_colors = true;
            }
        }
    }
    
    return 0;
}
