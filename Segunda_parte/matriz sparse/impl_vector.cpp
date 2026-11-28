#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

struct Elem { int fil, col, dato; };

class SparseMatrix
{
    vector<Elem> datos;
public:
    void set(int fil, int col, int dato)
    {
        auto it = lower_bound(datos.begin(), datos.end(), Elem{fil, col, 0},
            [](const Elem& a, const Elem& b) {
                return a.fil < b.fil || (a.fil == b.fil && a.col < b.col);
            });
        bool existe = it != datos.end() && it->fil == fil && it->col == col;

        if (dato == 0) {
            if (existe) datos.erase(it);
        } else if (existe) {
            it->dato = dato;
        } else {
            datos.insert(it, {fil, col, dato});
        }
    }

    void print() const
    {
        cout << "------Mat-----" << endl;
        for (const Elem& e : datos)
            cout << "[" << e.fil << "][" << e.col << "] = " << e.dato << endl;
        cout << "------FIN Mat-----" << endl;
    }
};
