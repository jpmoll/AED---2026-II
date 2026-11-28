#include <iostream>
#include <forward_list>
using namespace std;

struct Elem {
  int fil;
  int col;
  int dato;
};

class SparseMatrix
{
    forward_list<Elem> datos;
public:
    void set(int fil, int col, int dato)
    {
        auto prev = datos.before_begin();
        auto it = datos.begin();
        while (it != datos.end() &&
               (it->fil < fil || (it->fil == fil && it->col < col))) {
            prev = it;
            ++it;
        }
        bool existe = it != datos.end() && it->fil == fil && it->col == col;

        if (dato == 0) {
            if (existe) datos.erase_after(prev);
        } else if (existe) {
            it->dato = dato;
        } else {
            datos.insert_after(prev, {fil, col, dato});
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
