#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <ctime>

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

void kmeans(vector<vector<double>>& datos, int n, int k, int semilla, char ejer, ofstream& tiempos, ofstream& grupos)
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
        for(int i = 0; i < n; i++)
        {
            int cercano = 0;
            double menor = euclidianaCuadratica(datos[i], centroides[0]);

            for(int j = 1; j < k; j++)
            {
                double d = euclidianaCuadratica(datos[i], centroides[j]);

                if(d < menor)
                {
                    menor = d;
                    cercano = j;
                }
            }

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
    ofstream tiempos("tiempos_bruta.csv");
    ofstream grupos("grupos_bruta.csv");
    
    if(!tiempos || !grupos)
    {
        cout << "No se pudieron crear los CSV de resultados" << endl;
        return 1;
    }

    tiempos << "ejercicio,n,k,semilla,tiempo_ms" << endl;
    grupos << "corrida,tipo,grupo,x,y" << endl;
    
    // Ejercicio 1b
    for(int corrida = 1; corrida <= 10; corrida++)
    {
        kmeans(datos, 2400, 18, corrida, 'b', tiempos, grupos);
    }

    // Ejercicio 1c
    for(int k : {5, 15, 25, 50, 75})
    {
        for(int n : {1000, 1150, 1300, 1450, 1600, 1750, 1900, 2050, 2200, 2400})
        {
            kmeans(datos, n, k, 25, 'c', tiempos, grupos);
        }
    }

    // Ejercicio 1d
    for(int n : {1000, 1450, 1900, 2400})
    {
        for(int k : {5, 15, 25, 50, 75, 100, 125, 150, 200})
        {
            kmeans(datos, n, k, 25, 'd', tiempos, grupos);
        }
    }

    cout << "Resultados en tiempos_bruta.csv y grupos_bruta.csv" << endl;

    return 0;
}