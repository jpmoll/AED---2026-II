// =====================================================================
//  04_graph_finds.h   -->  VERSIÓN COMPLETA (con comentarios)
// =====================================================================
//  graph_finds HEREDA de Graph: tiene todo lo de Graph + 3 métodos para
//  BUSCAR CAMINOS:
//
//      Graph<N,E>
//          ▲
//          │ hereda (public)
//      graph_finds<N,E>  ── findPath             (BFS: 1 camino)
//                        ── precalcAllPaths      (BFS desde CADA nodo)
//                        ── findPathFromPreCalc  (leer la tabla)
//
//  EL PATRÓN QUE SE REPITE (apréndelo una vez, sirve para las 3):
//
//      visited[] : ¿ya pasé por este nodo?  (evita dar vueltas en ciclos)
//      prev[]    : "a v llegué desde u"     (para reconstruir el camino)
//      queue     : a quién visito después   (FIFO = por niveles = BFS)
//
//  Los 3 métodos devuelven IDS de nodos (posiciones en el vector), no
//  los datos. Camino vacío (size()==0) significa "no hay camino".
// =====================================================================

#pragma once

#include "01_graph.h"
#include <queue>        // queue<int> para el BFS
#include <algorithm>    // reverse

// ---------------------------------------------------------------------
// [1] LA CLASE Y LA HERENCIA
// ---------------------------------------------------------------------
template<typename N, typename E>
class graph_finds : public Graph<N,E>
{
private:
    // Tabla del precálculo:
    //   siguiente[i][j] = "si estoy en i y quiero ir a j, ¿a qué nodo doy
    //                      el PRIMER paso?"      (-1 = no hay camino)
    // Se llena en precalcAllPaths() y se lee en findPathFromPreCalc().
    vector<vector<int>> siguiente;

public:
    // Pasa 'dir' al constructor de la clase base Graph
    graph_finds(bool dir = false) : Graph<N,E>(dir) {}

    vector<int> findPath(int from, int to);              // [2]
    void        precalcAllPaths();                       // [3]
    vector<int> findPathFromPreCalc(int from, int to);   // [4]
};

//  ¿POR QUÉ 'this->' ?
//  Graph<N,E> es una plantilla "dependiente": el compilador no sabe qué
//  miembros tiene hasta que se instancia. Por eso, para usar algo heredado
//  (validateVertex, nodes, numVertices) hay que escribir  this->algo.


// ---------------------------------------------------------------------
// [2] findPath: BFS -> camino con MENOS ARISTAS (ignora los pesos)
// ---------------------------------------------------------------------
//  Ejemplo en el grafo de 02 (A=0,B=1,C=2,D=3):  findPath(0,3) -> {0,1,3}
//
//  Traza del BFS desde from=0:
//
//     cola = [0]                 visited = {0}
//     saco 0 -> vecinos 1 y 2:   prev[1]=0, prev[2]=0     cola = [1,2]
//     saco 1 -> vecino 3 nuevo:  prev[3]=1                cola = [2,3]
//     saco 2 -> vecino 3 ya visitado, lo ignoro
//     saco 3 == to  -> termino
//
//  Reconstruyo hacia atrás con prev:   3 -> 1 -> 0
//  Lo invierto:                        0, 1, 3
template<typename N, typename E>
vector<int> graph_finds<N,E>::findPath(int from, int to)
{
    this->validateVertex(from);  this->validateVertex(to);

    vector<int> path;

    // --- Las 3 piezas del BFS ---
    vector<bool> visited(this->numVertices, false);  // nadie visitado aún
    vector<int>  prev(this->numVertices, -1);        // -1 = "sin padre"
    queue<int>   q;                                  // cola normal (FIFO)

    visited[from] = true;      // el inicio cuenta como visitado
    q.push(from);              // y arranca la cola

    // --- Recorrido por niveles ---
    while (!q.empty())
    {
        int u = q.front();     // el que lleva más tiempo esperando
        q.pop();

        if (u == to) break;    // llegué al destino: ya no hace falta seguir

        // Miro a todos mis vecinos (la lista de adyacencia de u)
        for (auto& e : this->nodes[u].edges)
        {
            int v = e.to;      // v = id del vecino

            if (!visited[v])   // si NO lo había visitado...
            {
                visited[v] = true;   // lo marco (así no entra dos veces)
                prev[v]    = u;      // "a v llegué desde u"
                q.push(v);           // lo dejo en la cola para después
            }
        }
    }

    // --- ¿Llegué a 'to'? ---
    // Si to != from y nunca le asigné padre, no hay camino: devuelvo vacío.
    if (from != to && prev[to] == -1)
        return path;

    // --- Reconstrucción: voy de 'to' hacia 'from' siguiendo prev[] ---
    // 'from' tiene prev = -1, así que el for termina ahí.
    for (int at = to; at != -1; at = prev[at])
        path.push_back(at);

    reverse(path.begin(), path.end());   // salió al revés (to ... from)
    return path;
}


// ---------------------------------------------------------------------
// [3] precalcAllPaths: llenar la tabla 'siguiente' (BFS desde CADA nodo)
// ---------------------------------------------------------------------
//  Idea: pagar el costo UNA vez (N BFS) para que cada consulta posterior
//  no tenga que recorrer el grafo otra vez.
//
//  Para el grafo de 02 la tabla queda:
//
//                    j=0  j=1  j=2  j=3
//          i=0        0    1    2    1
//          i=1        0    1    0    3
//          i=2        0    0    2    3
//          i=3        1    1    2    3
//
//  (la diagonal guarda el propio nodo: "ya estoy ahí")
//
//  CÓMO SE SACA el primer paso de src hacia dst:
//  tras el BFS desde src tengo prev[]. Parto de dst y retrocedo hasta que
//  el padre sea src: el nodo en el que me detengo es el PRIMER paso.
//
//      src=0, dst=3:   prev[3]=1,  prev[1]=0 == src   -> primer paso = 1
template<typename N, typename E>
void graph_finds<N,E>::precalcAllPaths()
{
    int n = this->numVertices;

    // Tabla n x n llena de -1 ("todavía no hay camino")
    siguiente.assign(n, vector<int>(n, -1));

    // Un BFS completo por cada nodo origen
    for (int src = 0; src < n; src++)
    {
        // ---- BFS normal desde src (idéntico al de findPath, sin 'to') ----
        vector<bool> visited(n, false);
        vector<int>  prev(n, -1);
        queue<int>   q;

        visited[src] = true;
        q.push(src);

        while (!q.empty())
        {
            int u = q.front();
            q.pop();

            for (auto& e : this->nodes[u].edges)
            {
                int v = e.to;
                if (!visited[v])
                {
                    visited[v] = true;
                    prev[v]    = u;
                    q.push(v);
                }
            }
        }

        // ---- Con prev[] lleno, saco el primer paso hacia cada destino ----
        for (int dst = 0; dst < n; dst++)
        {
            if (dst == src)                 // ir a mí mismo: me quedo aquí
            {
                siguiente[src][dst] = src;
                continue;
            }

            if (prev[dst] == -1)            // BFS nunca llegó: inalcanzable
                continue;                   // (queda en -1)

            int paso = dst;
            while (prev[paso] != src)       // retrocedo hasta tocar a src
                paso = prev[paso];

            siguiente[src][dst] = paso;     // primer salto saliendo de src
        }
    }
}


// ---------------------------------------------------------------------
// [4] findPathFromPreCalc: leer el camino de la tabla (sin recorrer el grafo)
// ---------------------------------------------------------------------
//  Es como un GPS: en cada esquina la tabla dice "ahora ve a X".
//
//  Ejemplo  from=0, to=3:
//     camino = {0}
//     siguiente[0][3] = 1  -> camino = {0,1}
//     siguiente[1][3] = 3  -> camino = {0,1,3}   (actual == to: termina)
//
//  Sobre el "O(1)": cada PASO es O(1) (una lectura de la tabla). Armar el
//  vector completo cuesta proporcional al largo del camino. Lo importante
//  es que NO se vuelve a recorrer el grafo.
template<typename N, typename E>
vector<int> graph_finds<N,E>::findPathFromPreCalc(int from, int to)
{
    this->validateVertex(from);  this->validateVertex(to);

    vector<int> path;

    // ¿Se llamó antes a precalcAllPaths()? Si la tabla está vacía, no.
    if (siguiente.empty())
        return path;

    // -1 = el BFS no encontró camino entre estos dos nodos
    if (siguiente[from][to] == -1)
        return path;

    int actual = from;
    path.push_back(actual);

    while (actual != to)
    {
        actual = siguiente[actual][to];   // "tu siguiente paso es..."
        path.push_back(actual);
    }

    return path;
}
