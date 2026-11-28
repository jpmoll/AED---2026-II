#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cmath>
using namespace std;

/*
 * CHashTable<T, S, F, Z>
 *   T : tipo del dato (aquí string)
 *   S : estructura que guarda las colisiones de cada casillero (CList o CVector), recibe T
 *   F : function-object con la función de dispersión:  int operator()(const T&, int m)  -> [0, m)
 *   Z : tamaño de la tabla
 *
 * Uso:   CHashTable<string, CList, HPoli31, 67> t;   t.insert("Cruz Ponce Fernanda Raquel");
 */

// =====================================================================================
//  ESTRUCTURAS S  (misma interfaz: insert, find, remove, size)
// =====================================================================================
template <typename T>
class CList {                                    // lista simplemente enlazada
    struct Node {
        T v; Node* next;
        Node(const T& x) : v(x), next(nullptr) {}
    };
    Node* head;
    int n;

    bool find(const T& x, Node**& pp) {          // pp = puntero al puntero que apunta al nodo
        pp = &head;
        while (*pp && !((*pp)->v == x)) pp = &((*pp)->next);
        return *pp != nullptr;
    }
public:
    CList() : head(nullptr), n(0) {}
    ~CList() {
        while (head) { Node* t = head; head = head->next; delete t; }
    }
    CList(const CList&) = delete;
    CList& operator=(const CList&) = delete;

    int size() const { return n; }
    bool find(const T& x) { Node** pp; return find(x, pp); }
    bool insert(const T& x) {                    // false si ya estaba
        Node** pp;
        if (find(x, pp)) return false;
        *pp = new Node(x);                       // al final de la lista
        n++;
        return true;
    }
    bool remove(const T& x) {
        Node** pp;
        if (!find(x, pp)) return false;
        Node* t = *pp; *pp = t->next; delete t; n--;
        return true;
    }
};

template <typename T>
class CVector {                                  // arreglo dinámico (duplica su capacidad)
    T* a;
    int n, cap;

    int pos(const T& x) const {
        for (int i = 0; i < n; i++) if (a[i] == x) return i;
        return -1;
    }
public:
    CVector() : a(new T[2]), n(0), cap(2) {}
    ~CVector() { delete[] a; }
    CVector(const CVector&) = delete;
    CVector& operator=(const CVector&) = delete;

    int size() const { return n; }
    T& operator[](int i) { return a[i]; }
    bool find(const T& x) const { return pos(x) != -1; }
    void push_back(const T& x) {
        if (n == cap) {
            T* b = new T[cap * 2];
            for (int i = 0; i < n; i++) b[i] = a[i];
            delete[] a; a = b; cap *= 2;
        }
        a[n++] = x;
    }
    bool insert(const T& x) {
        if (find(x)) return false;
        push_back(x);
        return true;
    }
    bool remove(const T& x) {
        int i = pos(x);
        if (i == -1) return false;
        a[i] = a[--n];                           // el orden no importa en una colisión
        return true;
    }
};

// =====================================================================================
//  FUNCIONES DE DISPERSIÓN F  (todas devuelven un índice en [0, m), todo con int)
//  Horner con % m en cada paso: el número nunca crece, no hay desborde.
//  (unsigned char) porque letras como la ñ en UTF-8 son bytes > 127 y char los vería negativos.
// =====================================================================================

// MALA: suma de códigos. "ab" y "ba" dan igual, y las sumas se amontonan en el centro.
struct HSuma {
    int operator()(const string& s, int m) const {
        int h = 0;
        for (char c : s) h = (h + (unsigned char)c) % m;
        return h;
    }
};

// REGULAR: suma ponderada por posición: c0*1 + c1*2 + c2*3 + ...   (ya distingue el orden)
struct HPosicion {
    int operator()(const string& s, int m) const {
        int h = 0, i = 1;
        for (char c : s) { h = (h + (unsigned char)c * i) % m; i++; }
        return h;
    }
};

// BUENA y la más fácil de memorizar: polinomial base 31
struct HPoli31 {
    int operator()(const string& s, int m) const {
        int h = 0;
        for (char c : s) h = (h * 31 + (unsigned char)c) % m;
        return h;
    }
};

// Igual con base 131 (otra base típica, mayor que el alfabeto)
struct HPoli131 {
    int operator()(const string& s, int m) const {
        int h = 0;
        for (char c : s) h = (h * 131 + (unsigned char)c) % m;
        return h;
    }
};

// DJB2: empieza en 5381 y multiplica por 33
struct HDjb2 {
    int operator()(const string& s, int m) const {
        int h = 5381 % m;
        for (char c : s) h = (h * 33 + (unsigned char)c) % m;
        return h;
    }
};

// MULTIPLICATIVA: primero un entero (Horner base 31 módulo un primo grande), luego floor(m*frac(x*A))
struct HMult {
    int operator()(const string& s, int m) const {
        int x = 0;
        for (char c : s) x = (x * 31 + (unsigned char)c) % 1000003;
        double y = x * 0.6180339887;
        y = y - (long long)y;                    // parte decimal
        return (int)(m * y);
    }
};

// =====================================================================================
//  ESTADÍSTICAS de la distribución
// =====================================================================================
struct Stats {
    int n = 0;            // elementos
    int vacios = 0;       // casilleros sin elementos
    int colisiones = 0;   // elementos que cayeron en un casillero ya ocupado  = sum( max(0, c-1) )
    int maxLista = 0;     // lista más larga
    double media = 0;     // n / Z
    double varianza = 0;  // varianza de los tamaños de lista
    double indice = 0;    // varianza / media: ~1 = reparto uniforme; >1 = amontonado
};

template <typename T, template <typename> class S, typename F, int Z>
class CHashTable {
    S<T> tabla[Z];       // Z casilleros, cada uno una estructura S
    F hash;
    int n;
public:
    CHashTable() : n(0) {}

    int index(const T& k) const { return hash(k, Z); }

    bool insert(const T& k) {
        if (!tabla[index(k)].insert(k)) return false;
        n++;
        return true;
    }
    bool find(const T& k) { return tabla[index(k)].find(k); }
    bool remove(const T& k) {
        if (!tabla[index(k)].remove(k)) return false;
        n--;
        return true;
    }
    int size() const { return n; }
    int slotSize(int i) const { return tabla[i].size(); }

    Stats stats() const {
        Stats s;
        s.n = n;
        s.media = (double)n / Z;
        for (int i = 0; i < Z; i++) {
            int c = tabla[i].size();
            if (c == 0) s.vacios++;
            if (c > 1) s.colisiones += c - 1;
            if (c > s.maxLista) s.maxLista = c;
            s.varianza += (c - s.media) * (c - s.media);
        }
        s.varianza /= Z;
        s.indice = s.media > 0 ? s.varianza / s.media : 0;
        return s;
    }

    // Histograma: una fila por casillero, un '#' por elemento
    void print() const {
        for (int i = 0; i < Z; i++) {
            cout << "  [" << setw(3) << i << "] ";
            for (int j = 0; j < tabla[i].size(); j++) cout << '#';
            cout << "\n";
        }
    }
};

// =====================================================================================
//  PRUEBAS
// =====================================================================================
const int NF = 6;
const char* nombresF[NF] = {"Suma", "Posicion", "Poli31", "Poli131", "Djb2", "Mult"};

// colisiones esperadas si la dispersión fuera perfectamente aleatoria (referencia)
double colisionesIdeal(int n, int m) {
    return n - m * (1.0 - pow(1.0 - 1.0 / m, n));
}

const int NF_ = NF;
template <int Z, typename F>
void probar(int id, CVector<string>& claves, double* tot, bool verbose) {
    CHashTable<string, CList, F, Z> t;
    for (int i = 0; i < claves.size(); i++) t.insert(claves[i]);
    Stats s = t.stats();
    cout << "  " << left << setw(9) << nombresF[id] << right
         << setw(11) << s.colisiones << setw(9) << s.vacios << setw(8) << s.maxLista
         << setw(11) << fixed << setprecision(2) << s.indice << "\n";
    tot[id] += s.colisiones;
    tot[NF + id] += fabs(s.indice - 1.0);        // qué tan lejos está de un reparto uniforme
    if (verbose) t.print();
}

template <int Z>
void tamano(CVector<string>& claves, double* tot, bool verbose = false) {
    cout << "\n Z = " << Z << "   (n = " << claves.size() << ", ideal aleatorio ~ "
         << fixed << setprecision(1) << colisionesIdeal(claves.size(), Z) << " colisiones)\n";
    cout << "  " << left << setw(9) << "funcion" << right << setw(11) << "colisiones"
         << setw(9) << "vacios" << setw(8) << "maxLis" << setw(11) << "var/media" << "\n";
    probar<Z, HSuma>(0, claves, tot, verbose);
    probar<Z, HPosicion>(1, claves, tot, verbose);
    probar<Z, HPoli31>(2, claves, tot, verbose);
    probar<Z, HPoli131>(3, claves, tot, verbose);
    probar<Z, HDjb2>(4, claves, tot, verbose);
    probar<Z, HMult>(5, claves, tot, verbose);
}

void campeonato(const char* titulo, CVector<string>& claves, bool verbose = false) {
    cout << "\n##############################################################\n"
         << "# " << titulo << "  (" << claves.size() << " nombres)\n"
         << "##############################################################";
    double tot[2 * NF] = {0};
    tamano<67>(claves, tot, verbose);
    tamano<71>(claves, tot);
    tamano<79>(claves, tot);
    tamano<97>(claves, tot);
    tamano<101>(claves, tot);
    cout << "\n TOTAL en los 5 tamaños:   colisiones | sum|var/media - 1|  (menos = mejor)\n";
    int mejor = 0;
    for (int i = 0; i < NF; i++) {
        cout << "  " << left << setw(9) << nombresF[i] << right << setw(10) << (int)tot[i]
             << setw(14) << setprecision(2) << tot[NF + i] << "\n";
        if (tot[NF + i] < tot[NF + mejor]) mejor = i;
    }
    cout << " >> Reparto más homogéneo: " << nombresF[mejor]
         << "  (si la diferencia es pequeña, es ruido: faltan datos)\n";
}

// ---------- datos ----------
const char* DATOS[][2] = {
    {"Andrade Rios", "Jaime Gabriel"}, {"Apaza Calizaya", "Sergio Derzu"},
    {"Baca Flores", "Gabriel Alejandro"}, {"Barreros Rodriguez", "Olga Angelica"},
    {"Benique Huaman", "Ruth Mery"}, {"Bravo Rivera", "Rodrigo Diogo Emanuel"},
    {"Bustamante Mamani", "Gustavo Raul"}, {"Cama Choque", "Edison Nicolas"},
    {"Camaña Champi", "Fernando Jose"}, {"Carrera Alfaro", "Samir Fabrizio"},
    {"Conchacalla Quispe", "Miguel Angel"}, {"Concha Castro", "Ana Cecilia"},
    {"Cruz Ponce", "Fernanda Raquel"}, {"Failoc Castro", "Ariana Camila"},
    {"Farfan Begazo", "Luciana Milagros"}, {"Gonzales Begazo", "Ivan Alexandrovich"},
    {"Huaman Amanqui", "Victor Santiago"}, {"Lajo Atayupanqui", "Anibal"},
    {"Loayza Paucar", "Leonardo Andre"}};

int main(int argc, char** argv) {
    CVector<string> ape, nom;

    if (argc >= 2) {                             // archivo TSV exportado del Sheets: Apellidos<TAB>Nombres
        ifstream in(argv[1]);
        if (!in) { cout << "No pude abrir " << argv[1] << "\n"; return 1; }
        string linea;
        while (getline(in, linea)) {
            if (!linea.empty() && linea.back() == '\r') linea.pop_back();
            size_t tab = linea.find('\t');
            if (tab == string::npos || linea.compare(0, 9, "Apellidos") == 0) continue;
            ape.push_back(linea.substr(0, tab));
            nom.push_back(linea.substr(tab + 1));
        }
    } else {
        for (auto& f : DATOS) { ape.push_back(f[0]); nom.push_back(f[1]); }
    }

    // Conjunto A: "Apellidos Nombres" tal cual
    CVector<string> reales;
    for (int i = 0; i < ape.size(); i++) reales.insert(ape[i] + " " + nom[i]);

    // Conjunto B: todas las combinaciones apellido x nombre (más datos => la comparación se nota)
    CVector<string> combos;
    for (int i = 0; i < ape.size(); i++)
        for (int j = 0; j < nom.size(); j++) combos.insert(ape[i] + " " + nom[j]);

    bool verbose = argc >= 3;                    // 2do argumento cualquiera: imprime el histograma de Z=67
    campeonato("CONJUNTO A: nombres reales", reales, verbose);
    campeonato("CONJUNTO B: combinaciones apellido x nombre", combos);

    // S es intercambiable: mismo resultado con CVector que con CList
    CHashTable<string, CList, HPoli31, 67> a;
    CHashTable<string, CVector, HPoli31, 67> b;
    for (int i = 0; i < combos.size(); i++) { a.insert(combos[i]); b.insert(combos[i]); }
    Stats sa = a.stats(), sb = b.stats();
    cout << "\nCList vs CVector con Poli31, Z=67: colisiones " << sa.colisiones << " vs " << sb.colisiones
         << (sa.colisiones == sb.colisiones ? "  (iguales: S no cambia la dispersión, solo el costo de buscar)\n" : "  (¡distintos!)\n");
    cout << "find(\"Cruz Ponce Fernanda Raquel\") = " << boolalpha << a.find("Cruz Ponce Fernanda Raquel") << "\n";
    return 0;
}
