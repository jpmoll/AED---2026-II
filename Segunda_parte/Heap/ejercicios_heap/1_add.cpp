#include <iostream>
#include <vector>
#include <algorithm>
#include <functional>
using namespace std;

void check(bool ok, const char* nombre) {
    cout << (ok ? "[OK]    " : "[FALLA] ") << nombre << "\n";
}

class Heap {
public:
    int datos[10];
    int n = 0;
    int capacidad = 10;
    
    int parent(int i){
        return (i-1)/2;
    }
    
    int child(int i, int c){
        return 2 * i + c + 1;
    }

    /// nuevo
    void siftUpRec(int i) {
        if (i == 0) {
            return;
        }
        
        int p = parent(i);
        
        if (datos[i] > datos[p]) {
            swap(datos[i], datos[p]);
            siftUpRec(p);
        }
    }
    /// nuevo
    
    
    // programadado para que siempre sea un max
    
    void siftUpIter(int i) {
        while(i > 0 && (datos[i] > datos[parent(i)])){
            swap(datos[i], datos[parent(i)]);
            i = parent(i);
        }
    }

    // A) por valor (usa siftUpRec). false si esta lleno
    bool add(int valor) {
        // n es el siguiente espacio disponible
        if (n == capacidad) {return 0;}
        datos[n] = valor;
        siftUpRec(n);
        n++;
        return true;
    }
    
    // B) por puntero (usa siftUpIter). false si es nullptr o esta lleno
    bool add(const int* valor) {
        if (n == capacidad) {return 0;}
        datos[n] = *valor;
        siftUpRec(n);
        n++;
        return true;
    }
    
    // C) varios valores: arreglo y cantidad
    void add(const int valores[], int cantidad) {
        if ((n + cantidad) >= capacidad) {return;}
        for (int i = 0; i < cantidad; i++){
            datos[n+i] = valores[i];
            siftUpRec(n+i);
        }
        n += cantidad;
    }
    // D) vector por referencia constante
    void add(const vector<int>& valores) {
        if ((n + valores.size()) >= capacidad) {return;}
        for (int i = 0; i < valores.size(); i++){
            datos[n+i] = valores[i];
            siftUpRec(n+i);
        }
        n += valores.size();
    }

    bool igual(const vector<int>& v) const { return vector<int>(datos, datos + n) == v; }
};

int main() {
    const int x[] = {10, 4, 15, 20, 8};
    const vector<int> esperado = {20, 15, 10, 4, 8};

    Heap a, b, c, d;
    for (int v : x) { a.add(v); b.add(&v); }
    c.add(x, 5);
    d.add(vector<int>(x, x + 5));

    check(a.igual(esperado), "A: por valor");
    check(b.igual(esperado), "B: por puntero");
    check(c.igual(esperado), "C: arreglo");
    check(d.igual(esperado), "D: vector");
    Heap lleno;
    for (int i = 0; i < 10; i++) lleno.add(i);
    check(lleno.n == 10 && !lleno.add(99), "Heap lleno");
}
