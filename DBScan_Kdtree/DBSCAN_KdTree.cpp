#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <stdexcept>

using namespace std;

struct Punto
{
    vector<double> coords;
    int grupo = -2; // -2 sin asignar, -1 ruido
    bool visitado = false;
};

vector<Punto> leer_csv(const string& nombre)
{
    ifstream archivo(nombre);
    if(!archivo)
        throw runtime_error("No se pudo abrir el CSV.");

    vector<Punto> puntos;
    string linea;
    size_t dimensiones = 0;
    while(getline(archivo, linea))
    {
        const string espacios = " \t\r";
        size_t ultimo = linea.find_last_not_of(espacios);
        if(ultimo == string::npos)
            continue;
        linea.erase(ultimo + 1);

        stringstream fila(linea);
        string campo;
        Punto punto;
        size_t columnas = 0;
        while(getline(fila, campo, ','))
        {
            ++columnas;
            if(campo.find_first_not_of(espacios) == string::npos)
                throw runtime_error("El CSV tiene una celda vacia.");
            try
            {
                size_t fin;
                double valor = stod(campo, &fin);
                if(isfinite(valor) && campo.find_first_not_of(espacios, fin) == string::npos)
                    punto.coords.push_back(valor);
            }
            catch(const invalid_argument&)
            {
                // Los nombres de la cabecera no son números.
            }
        }
        if(columnas < 2 || linea.back() == ',' || (dimensiones && columnas != dimensiones))
            throw runtime_error("Revisa la cantidad de columnas del CSV.");
        if(dimensiones == 0 && punto.coords.empty())
        {
            dimensiones = columnas; // Cabecera opcional.
            continue;
        }
        if(punto.coords.size() != columnas)
            throw runtime_error("Las coordenadas deben ser numeros finitos.");
        dimensiones = columnas;
        puntos.push_back(punto);
    }
    if(puntos.empty())
        throw runtime_error("El CSV no contiene puntos.");
    return puntos;
}

double distanciaCuadrada(const Punto& a, const Punto& b)
{
    double suma = 0;
    for(size_t i = 0; i < a.coords.size(); ++i)
    {
        double diferencia = a.coords[i] - b.coords[i];
        suma += diferencia * diferencia;
    }
    return suma;
}

int contarOutliers(const vector<Punto>& puntos)
{
    int cantidad = 0;
    for(const Punto& punto : puntos)
    {
        if(punto.grupo == -1)
            ++cantidad;
    }
    return cantidad;
}

void guardar_resultado_csv(const vector<Punto>& puntos, const string& nombre)
{
    ofstream archivo(nombre);
    if(!archivo)
        throw runtime_error("No se pudo guardar el resultado.");

    archivo << setprecision(17);
    for(size_t i = 0; i < puntos[0].coords.size(); ++i)
        archivo << "x" << i + 1 << ",";
    archivo << "grupo\n";
    for(const Punto& punto : puntos)
    {
        for(double valor : punto.coords)
            archivo << valor << ",";
        archivo << punto.grupo << "\n";
    }
}

string nombreDataset(const string& ruta)
{
    size_t inicio = ruta.find_last_of("/\\");
    inicio = (inicio == string::npos) ? 0 : inicio + 1;
    size_t fin = ruta.find_last_of('.');
    if(fin == string::npos || fin < inicio)
        fin = ruta.size();
    return ruta.substr(inicio, fin - inicio);
}

struct NodoKD
{
    int indice, dim;
    NodoKD* izq;
    NodoKD* der;
};

NodoKD* construirKDTree(const vector<Punto>& puntos, vector<int>& indices, int inicio, int fin, int dim)
{
    if(inicio >= fin)
        return nullptr;

    int medio = (inicio + fin) / 2;
    nth_element(indices.begin() + inicio, indices.begin() + medio, indices.begin() + fin,
                [&](int a, int b)
                {
                    return puntos[a].coords[dim] < puntos[b].coords[dim];
                });

    int siguiente = (dim + 1) % puntos[0].coords.size();
    NodoKD* nodo = new NodoKD{indices[medio], dim, nullptr, nullptr};
    nodo->izq = construirKDTree(puntos, indices, inicio, medio, siguiente);
    nodo->der = construirKDTree(puntos, indices, medio + 1, fin, siguiente);
    return nodo;
}

void buscarVecinosRadio(const vector<Punto>& puntos, NodoKD* nodo, const Punto& consulta, double eps2, vector<int>& vecinos)
{
    if(nodo == nullptr)
        return;

    const Punto& punto = puntos[nodo->indice];
    if(distanciaCuadrada(consulta, punto) <= eps2)
        vecinos.push_back(nodo->indice);

    double diferencia = consulta.coords[nodo->dim] - punto.coords[nodo->dim];
    if(diferencia <= 0)
    {
        buscarVecinosRadio(puntos, nodo->izq, consulta, eps2, vecinos);
        if(diferencia * diferencia <= eps2)
            buscarVecinosRadio(puntos, nodo->der, consulta, eps2, vecinos);
    }
    else
    {
        buscarVecinosRadio(puntos, nodo->der, consulta, eps2, vecinos);
        if(diferencia * diferencia <= eps2)
            buscarVecinosRadio(puntos, nodo->izq, consulta, eps2, vecinos);
    }
}

vector<int> buscarVecinos(const vector<Punto>& puntos, NodoKD* raiz, int idx, double eps2)
{
    vector<int> vecinos;
    buscarVecinosRadio(puntos, raiz, puntos[idx], eps2, vecinos);
    return vecinos;
}

void liberarKDTree(NodoKD* nodo)
{
    if(nodo == nullptr)
        return;
    liberarKDTree(nodo->izq);
    liberarKDTree(nodo->der);
    delete nodo;
}

void expandirGrupo(vector<Punto>& puntos, NodoKD* raiz, int grupo, double eps2, size_t minPuntos, vector<int>& semillas)
{
    // Etiquetar los vecinos de la primera consulta sin mover puntos de otro grupo.
    for(int vecino : semillas)
    {
        if(puntos[vecino].grupo < 0)
            puntos[vecino].grupo = grupo;
    }

    for(size_t i = 0; i < semillas.size(); ++i)
    {
        int actual = semillas[i];
        if(puntos[actual].visitado || puntos[actual].grupo != grupo)
            continue;

        puntos[actual].visitado = true;
        vector<int> nuevos = buscarVecinos(puntos, raiz, actual, eps2);
        if(nuevos.size() < minPuntos)
            continue;

        for(int vecino : nuevos)
        {
            if(puntos[vecino].grupo < 0)
            {
                puntos[vecino].grupo = grupo;
                semillas.push_back(vecino);
            }
        }
    }
}

int dbscan(vector<Punto>& puntos, double eps2, size_t minPuntos)
{
    vector<int> indices;
    for(size_t i = 0; i < puntos.size(); ++i)
        indices.push_back(i);
    NodoKD* raiz = construirKDTree(puntos, indices, 0, indices.size(), 0);

    int grupos = 0;
    for(size_t i = 0; i < puntos.size(); ++i)
    {
        if(puntos[i].visitado)
            continue;

        puntos[i].visitado = true;
        vector<int> vecinos = buscarVecinos(puntos, raiz, i, eps2);
        if(vecinos.size() < minPuntos)
            puntos[i].grupo = -1;
        else
        {
            expandirGrupo(puntos, raiz, grupos, eps2, minPuntos, vecinos);
            ++grupos;
        }
    }
    liberarKDTree(raiz);
    return grupos;
}

int main()
{
    try
    {
        string ruta;
        double eps;
        int minPuntos;
        cout << "Ruta del CSV: ";
        getline(cin, ruta);
        cout << "eps y min_samples: ";
        if(!(cin >> eps >> minPuntos) || eps <= 0 || minPuntos < 1 ||
           !isfinite(eps * eps) || eps * eps == 0)
            throw runtime_error("Usa eps positivo y min_samples entero positivo.");

        vector<Punto> puntos = leer_csv(ruta);
        auto inicio = chrono::steady_clock::now();
        int grupos = dbscan(puntos, eps * eps, minPuntos);
        auto fin = chrono::steady_clock::now();
        double ms = chrono::duration<double, milli>(fin - inicio).count();

        string salida = "resultado_kdtree_" + nombreDataset(ruta) + ".csv";
        guardar_resultado_csv(puntos, salida);
        cout << "Clusters: " << grupos << " | Outliers: " << contarOutliers(puntos) << "\n";
        cout << "Tiempo (ms): " << fixed << setprecision(6) << ms << "\n";
        cout << "Resultado guardado en " << salida << "\n";
    }
    catch(const exception& error)
    {
        cerr << error.what() << "\n";
        return 1;
    }
    return 0;
}