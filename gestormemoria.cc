#include <algorithm>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
using namespace std;


const int MEMORIA_TOTAL = 2000;
const int UNIDAD = 100;               
const int UNIDADES_POR_CARACTER = 25;   

const char *FICHERO_TXT = "particiones.txt";
const char *FICHERO_HTML = "particiones.html";


struct Peticion{
	string proceso;
	int llegada;
	int memoria;        
	int tiempo;
};


struct Elemento{
	int comienzo;
	string proceso;     
	int tamanyo;
	int fin;            
};

typedef vector<Elemento> Memoria;


struct Instantanea{
	int instante;
	Memoria memoria;
};

enum Algoritmo { PEOR_HUECO = 1, MEJOR_HUECO = 2 };



static int redondear(int memoria){
	if(memoria < 1) memoria = 1;
	return ((memoria + UNIDAD - 1) / UNIDAD) * UNIDAD;
}

static bool porLlegada(const Peticion &a, const Peticion &b){
	return a.llegada < b.llegada;
}


bool leerPeticiones(const string &fichero, vector<Peticion> &peticiones){
	ifstream fich(fichero.c_str());
	string texto;
	int numLinea = 0;

	if(!fich.is_open()){
		return false;
	}
	while(getline(fich, texto)){
		numLinea++;
		istringstream in(texto);
		Peticion p;

		if(!(in >> p.proceso)){
			continue;   
		}
		if(!(in >> p.llegada >> p.memoria >> p.tiempo)){
			cout << "Linea " << numLinea << " mal formada, se ignora: " << texto << endl;
			continue;
		}
		if(p.llegada < 0 || p.tiempo < 1){
			cout << "Linea " << numLinea << " con llegada o tiempo no validos, se ignora: "
			     << texto << endl;
			continue;
		}
		p.memoria = redondear(p.memoria);
		if(p.memoria > MEMORIA_TOTAL){
			cout << "Proceso " << p.proceso << " descartado: pide " << p.memoria
			     << " y la memoria total es " << MEMORIA_TOTAL << endl;
		}
		else{
			peticiones.push_back(p);
		}
	}
	stable_sort(peticiones.begin(), peticiones.end(), porLlegada);
	return true;
}

void imprimirPeticiones(const vector<Peticion> &peticiones){
	cout << "Peticiones (memoria ya redondeada a multiplos de " << UNIDAD << "):" << endl;
	for(const Peticion &p : peticiones){
		cout << "  " << p.proceso << " llegada=" << p.llegada
		     << " memoria=" << p.memoria << " tiempo=" << p.tiempo << endl;
	}
	cout << endl;
}



Memoria crearMemoria(){
	Memoria memoria;
	memoria.push_back({0, "", MEMORIA_TOTAL, -1});
	return memoria;
}


static void fusionarHuecos(Memoria &memoria){
	int i = 1;
	while(i < (int)memoria.size()){
		if(memoria[i].proceso.empty() && memoria[i-1].proceso.empty()){
			memoria[i-1].tamanyo += memoria[i].tamanyo;
			memoria.erase(memoria.begin() + i);
		}
		else{
			i++;
		}
	}
}


void liberar(Memoria &memoria, int instante){
	for(Elemento &e : memoria){
		if(!e.proceso.empty() && e.fin <= instante){
			e.proceso = "";
			e.fin = -1;
		}
	}
	fusionarHuecos(memoria);
}


void asignar(Memoria &memoria, int pos, const Peticion &pet, int instante){
	if(memoria[pos].tamanyo == pet.memoria){
		memoria[pos].proceso = pet.proceso;
		memoria[pos].fin = instante + pet.tiempo;
	}
	else{
		Elemento nuevo;
		nuevo.comienzo = memoria[pos].comienzo;
		nuevo.proceso = pet.proceso;
		nuevo.tamanyo = pet.memoria;
		nuevo.fin = instante + pet.tiempo;
		memoria[pos].comienzo += nuevo.tamanyo;
		memoria[pos].tamanyo -= nuevo.tamanyo;
		memoria.insert(memoria.begin() + pos, nuevo);
	}
}


bool estaVacia(const Memoria &memoria){
	return memoria.size() == 1 && memoria[0].proceso.empty();
}


static bool esHuecoValido(const Elemento &e, const Peticion &pet){
	return e.proceso.empty() && e.tamanyo >= pet.memoria;
}


int buscarPeorHueco(const Memoria &memoria, const Peticion &pet){
	int pos = -1;
	for(int i = 0; i < (int)memoria.size(); i++){
		if(esHuecoValido(memoria[i], pet)
		   && (pos == -1 || memoria[i].tamanyo > memoria[pos].tamanyo)){
			pos = i;
		}
	}
	return pos;
}

int buscarMejorHueco(const Memoria &memoria, const Peticion &pet){
	int pos = -1;
	for(int i = 0; i < (int)memoria.size(); i++){
		if(esHuecoValido(memoria[i], pet)
		   && (pos == -1 || memoria[i].tamanyo < memoria[pos].tamanyo)){
			pos = i;
		}
	}
	return pos;
}


int buscarHueco(const Memoria &memoria, const Peticion &pet, Algoritmo alg){
	if(alg == PEOR_HUECO){
		return buscarPeorHueco(memoria, pet);
	}
	return buscarMejorHueco(memoria, pet);
}

string nombreAlgoritmo(Algoritmo alg){
	return alg == PEOR_HUECO ? "peor hueco" : "mejor hueco";
}



string linea(int instante, const Memoria &memoria){
	ostringstream out;
	out << instante;
	for(const Elemento &e : memoria){
		out << " [" << e.comienzo << " "
		    << (e.proceso.empty() ? "hueco" : e.proceso) << " "
		    << e.tamanyo << "]";
	}
	return out.str();
}


string estado(const Memoria &memoria){
	ostringstream out;
	for(const Elemento &e : memoria){
		out << e.comienzo << ":" << e.proceso << ":" << e.tamanyo << ";";
	}
	return out.str();
}


string barraASCII(const Memoria &memoria){
	string barra = "|";
	for(const Elemento &e : memoria){
		int ancho = e.tamanyo / UNIDADES_POR_CARACTER;
		if(e.proceso.empty()){
			barra += string(ancho, '.');
		}
		else{
			string etiqueta = e.proceso;
			if((int)etiqueta.size() > ancho - 1){
				etiqueta = etiqueta.substr(0, ancho - 1);
			}
			barra += etiqueta + string(ancho - etiqueta.size(), '#');
		}
		barra += "|";
	}
	return barra;
}



static string escapar(const string &s){
	string r;
	for(char c : s){
		switch(c){
			case '&': r += "&amp;"; break;
			case '<': r += "&lt;"; break;
			case '>': r += "&gt;"; break;
			case '"': r += "&quot;"; break;
			default:  r += c;
		}
	}
	return r;
}

static string color(const string &proceso){
	if(proceso.empty()) return "#e8e8e8";
	unsigned h = 0;
	for(char c : proceso) h = h * 31 + (unsigned char)c;
	return "hsl(" + to_string(h % 360) + ",65%,70%)";
}

static void escribirCabecera(ofstream &h, const string &algoritmo){
	h << "<!DOCTYPE html><html lang=\"es\"><head><meta charset=\"utf-8\">"
	  << "<title>Gestor de memoria</title><style>"
	  << "body{font-family:sans-serif;margin:20px}"
	  << ".fila{display:flex;align-items:center;margin:3px 0}"
	  << ".t{width:60px;font-weight:bold;text-align:right;padding-right:10px}"
	  << ".mem{display:flex;width:1000px;height:30px;border:1px solid #444}"
	  << ".p{box-sizing:border-box;border-right:1px solid #444;font-size:12px;"
	  << "display:flex;align-items:center;justify-content:center;overflow:hidden;white-space:nowrap}"
	  << "</style></head><body><h2>Particiones dinamicas - " << algoritmo << "</h2>"
	  << "<p>Memoria total " << MEMORIA_TOTAL << ", unidad " << UNIDAD
	  << ". Pasa el raton por una particion para ver los detalles.</p>";
}

static void escribirFila(ofstream &h, const Instantanea &foto){
	h << "<div class=\"fila\"><div class=\"t\">t=" << foto.instante << "</div><div class=\"mem\">";
	for(const Elemento &e : foto.memoria){
		double pct = 100.0 * e.tamanyo / MEMORIA_TOTAL;
		string nombre = e.proceso.empty() ? "hueco" : escapar(e.proceso);
		h << "<div class=\"p\" style=\"width:" << pct << "%;background:" << color(e.proceso)
		  << "\" title=\"" << nombre << " inicio=" << e.comienzo << " tam=" << e.tamanyo << "\">"
		  << escapar(e.proceso) << "</div>";
	}
	h << "</div></div>\n";
}

void escribirHTML(const string &fichero, const vector<Instantanea> &historial,
                  const string &algoritmo){
	ofstream h(fichero.c_str());
	escribirCabecera(h, algoritmo);
	for(const Instantanea &foto : historial){
		escribirFila(h, foto);
	}
	h << "</body></html>\n";
}



static void asignarPendientes(Memoria &memoria, vector<Peticion> &peticiones,
                              int instante, Algoritmo alg){
	int i = 0;
	while(i < (int)peticiones.size()){
		int pos = -1;
		if(peticiones[i].llegada <= instante){
			pos = buscarHueco(memoria, peticiones[i], alg);
		}
		if(pos == -1){
			i++;
		}
		else{
			asignar(memoria, pos, peticiones[i], instante);
			peticiones.erase(peticiones.begin() + i);
		}
	}
}


static void registrar(int instante, const Memoria &memoria, ofstream &salida,
                      vector<Instantanea> &historial){
	salida << linea(instante, memoria) << endl;
	cout << setw(3) << instante << " " << barraASCII(memoria) << endl;
	historial.push_back({instante, memoria});
}

void gestor(vector<Peticion> peticiones, Algoritmo alg){
	Memoria memoria = crearMemoria();
	vector<Instantanea> historial;
	ofstream salida(FICHERO_TXT);
	string ultimo = estado(memoria);   
	int instante = 0;

	cout << "Algoritmo: " << nombreAlgoritmo(alg) << endl << endl;

	while(true){
		liberar(memoria, instante);                            
		asignarPendientes(memoria, peticiones, instante, alg);


		if(estado(memoria) != ultimo){
			registrar(instante, memoria, salida, historial);
			ultimo = estado(memoria);
		}

		if(peticiones.empty() && estaVacia(memoria)){
			break;
		}
		instante++;
	}

	escribirHTML(FICHERO_HTML, historial, nombreAlgoritmo(alg));
	cout << endl << "Resultado guardado en " << FICHERO_TXT
	     << " y " << FICHERO_HTML << endl;
}



string pedirFichero(){
	string fichero;
	cout << "Fichero de procesos: ";
	cin >> fichero;
	return fichero;
}

bool pedirAlgoritmo(Algoritmo &alg){
	int opcion = 0;
	while(opcion != PEOR_HUECO && opcion != MEJOR_HUECO){
		cout << PEOR_HUECO << ". Peor hueco" << endl
		     << MEJOR_HUECO << ". Mejor hueco" << endl
		     << "Opcion: ";
		if(!(cin >> opcion)){
			if(cin.eof()){
				return false;
			}
			cin.clear();                 
			cin.ignore(10000, '\n');
			opcion = 0;
		}
	}
	alg = (Algoritmo)opcion;
	return true;
}



int main(int argc, char *argv[]){
	vector<Peticion> peticiones;
	string fichero;
	Algoritmo alg;

	fichero = (argc >= 2) ? argv[1] : pedirFichero();

	if(!leerPeticiones(fichero, peticiones)){
		cout << "Error al leer el fichero " << fichero << endl;
		return 1;
	}
	imprimirPeticiones(peticiones);

	if(!pedirAlgoritmo(alg)){
		return 1;
	}
	gestor(peticiones, alg);
	return 0;
}
