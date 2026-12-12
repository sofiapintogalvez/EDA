#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <chrono>
#include <limits>

using namespace std;

vector<vector<double>> leerDatos()
{
    ifstream archivo("data2k.csv");
    vector<vector<double>> datos;
    string linea;

    if(!archivo.is_open())
    {
        cout << "No se pudo abrir el archivo" << endl;
        return datos;
    }

    while(getline(archivo, linea))
    {
        replace(linea.begin(), linea.end(), ',', ' ');
        stringstream ss(linea);
        vector<double> punto(2);

        if(ss >> punto[0] >> punto[1])
        {
            datos.push_back(punto);
        }
    }

    return datos;
}

double euclidianaCuadratica(vector<double>& v1, vector<double>& v2)
{
    double sum = 0;
    for(int i = 0; i < 2; i++)
    {
        double dif = v1[i] - v2[i];
        sum += dif * dif;
    }

    return sum;
}

struct KDNode
{
    vector<double> punto;
    int indice;
    KDNode* izq = nullptr;
    KDNode* der = nullptr;
};

class KDTree
{
    private:
        KDNode* raiz = nullptr;

        KDNode* insertar(KDNode* nodo, vector<double>& punto, int indice, int eje)
        {
            if(nodo == nullptr)
                return new KDNode{punto, indice};

            if(punto[eje] < nodo->punto[eje])
                nodo->izq = insertar(nodo->izq, punto, indice, 1 - eje);
            
            else
                nodo->der = insertar(nodo->der, punto, indice, 1 - eje);

            return nodo;
        }

        void buscar(KDNode* nodo, vector<double>& punto, int eje, int& cercano, double& menor)
        {
            if(nodo == nullptr)
                return;

            double d = euclidianaCuadratica(punto, nodo->punto);

            if(d < menor || (d == menor && nodo->indice < cercano))
            {
                menor = d;
                cercano = nodo->indice;
            }

            double dif = punto[eje] - nodo->punto[eje];
            KDNode* primero = nodo->izq;
            KDNode* segundo = nodo->der;

            if(dif >= 0)
                swap(primero, segundo);

            buscar(primero, punto, 1 - eje, cercano, menor);

            if(dif * dif <= menor)
                buscar(segundo, punto, 1 - eje, cercano, menor);
        }

        void liberar(KDNode* nodo)
        {
            if(nodo != nullptr)
            {
                liberar(nodo->izq);
                liberar(nodo->der);
                delete nodo;
            }
        }

        void insertar(vector<double>& punto, int indice)
        {
            raiz = insertar(raiz, punto, indice, 0);
        }

        int vecinoMasCercano(vector<double>& punto)
        {
            int cercano = -1;
            double menor = numeric_limits<double>::infinity();
            buscar(raiz, punto, 0, cercano, menor);
            return cercano;
        }

    public:
        KDTree() = default;
        KDTree(KDTree&) = delete;
        KDTree& operator=(KDTree&) = delete;

        ~KDTree() { liberar(raiz); }

        void kmeansKD(vector<vector<double>>& datos, int n, int k, int semilla, char ejer, ofstream& tiempos, ofstream& grupos);
};

void KDTree::kmeansKD(vector<vector<double>>& datos, int n, int k, int semilla, char ejer, ofstream& tiempos, ofstream& grupos)
{
    srand(semilla);
    vector<vector<double>> centroides;
    vector<int> posiciones;

    // PASO 1 -> CENTROIDES INICIALES RANDOM
    while((int)posiciones.size() < k)
    {
        int pos = rand() % n;
        bool repetido = false;

        for(int i = 0; i < (int)posiciones.size(); i++)
        {
            if(posiciones[i] == pos)
            {
                repetido = true;
                break;
            }
        }

        if(!repetido)
        {
            posiciones.push_back(pos);
            centroides.push_back(datos[pos]);
        }
    }

    vector<vector<double>> iniciales = centroides;
    auto inicio = chrono::steady_clock::now();
    vector<int> grupo(n, -1);
    bool cambio = true;

    while(cambio)
    {
        cambio = false;

        // PASO 2 -> ASIGNAR PUNTOS AL CLUSTER CON EL CENTROIDE MAS CERCANO
        KDTree arbol;
        for(int i = 0; i < k; i++)
        {
            arbol.insertar(centroides[i], i);
        }

        for(int i = 0; i < n; i++)
        {
            int cercano = arbol.vecinoMasCercano(datos[i]);

            if(grupo[i] != cercano)
            {
                grupo[i] = cercano;
                cambio = true;
            }
        }

        // PASO 3 -> ACTUALIZACION CENTROIDES, PROMEDIO DE LOS PUNTOS EN CADA CLUSTER
        for(int i = 0; i < k; i++)
        {
            vector<double> suma(2, 0);
            int cant = 0;

            for(int j = 0; j < n; j++)
            {
                if(grupo[j] == i)
                {
                    cant++;

                    for(int c = 0; c < 2; c++)
                    {
                        suma[c] += datos[j][c];
                    }
                }
            }

            if(cant > 0)
            {
                for(int c = 0; c < 2; c++)
                {
                    centroides[i][c] = suma[c] / cant;
                }
            }
        }
    }

    auto fin = chrono::steady_clock::now();
    double ms = chrono::duration<double, milli>(fin - inicio).count();
    tiempos << ejer << ',' << n << ',' << k << ',' << semilla << ',' << ms << endl;

    if(ejer == 'b')
    {
        for(int i = 0; i < n; i++)
        {
            grupos << semilla << ",punto," << grupo[i] + 1 << ',' << datos[i][0] << ',' << datos[i][1] << endl;
        }

        for(int i = 0; i < k; i++)
        {
            grupos << semilla << ",inicial," << i + 1 << ',' << iniciales[i][0] << ',' << iniciales[i][1] << endl;
            grupos << semilla << ",final," << i + 1 << ',' << centroides[i][0] << ',' << centroides[i][1] << endl;
        }
    }
}

int main()
{
    vector<vector<double>> datos = leerDatos();
    ofstream tiempos("tiempos_kd.csv");
    ofstream grupos("grupos_kd.csv");

    if(!tiempos || !grupos)
    {
        cout << "No se pudieron crear los CSV de resultados" << endl;
        return 1;
    }

    tiempos << "ejercicio,n,k,semilla,tiempo_ms" << endl;
    grupos << "corrida,tipo,grupo,x,y" << endl;

    KDTree kd;

    // Ejercicio 1b
    for(int corrida = 1; corrida <= 10; corrida++)
    {
        kd.kmeansKD(datos, 2400, 18, corrida, 'b', tiempos, grupos);
    }

    // Ejercicio 1c
    for(int k : {5, 15, 25, 50, 75})
    {
        for(int n : {1000, 1150, 1300, 1450, 1600, 1750, 1900, 2050, 2200, 2400})
        {
            kd.kmeansKD(datos, n, k, 25, 'c', tiempos, grupos);
        }
    }

    // Ejercicio 1d
    for(int n : {1000, 1450, 1900, 2400})
    {
        for(int k : {5, 15, 25, 50, 75, 100, 125, 150, 200})
        {
            kd.kmeansKD(datos, n, k, 25, 'd', tiempos, grupos);
        }
    }

    cout << "Resultados en tiempos_kd.csv y grupos_kd.csv" << endl;

    return 0;
}