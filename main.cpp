#include <iostream>  // Para usar cout y cin
#include <string>    // Para usar el tipo string
#include <fstream>   // Para leer y escribir archivos
using namespace std;

// Prototipos: le avisamos al compilador que estas funciones existen antes de usarlas
void ejercicio_RLE();
void ejercicio_LZ78();
void ejercicio_encriptacion();
void ejercicio_integracion();


// 5.1 COMPRESION RLE

// Recibe el texto original y devuelve la version comprimida
// Ejemplo: "AAAABBBCC" -> "4A3B2C"
string comprimir_RLE(string texto) {
    string resultado = "";
    int n = texto.length(); // Total de caracteres del texto
    int i = 0;

    while (i < n) {
        char letra_actual = texto[i]; // Letra que estamos analizando
        int contador = 1;             // Cuenta cuantas veces se repite

        // Seguimos contando mientras la siguiente letra sea igual a la actual
        while (i + contador < n && texto[i + contador] == letra_actual)
            contador++;

        // Guardamos: numero de repeticiones + la letra (ej: "4A")
        resultado += to_string(contador) + letra_actual;

        // Saltamos al siguiente grupo de letras
        i += contador;
    }
    return resultado;
}

// Recibe el texto comprimido y devuelve el texto original
// Ejemplo: "4A3B2C" -> "AAAABBBCC"
string descomprimir_RLE(string comprimido) {
    string resultado = "";
    int n = comprimido.length();
    int i = 0;

    while (i < n) {
        string num_str = "";

        // Leemos todos los digitos seguidos (puede ser "12", "3", etc.)
        while (i < n && isdigit(comprimido[i])) {
            num_str += comprimido[i];
            i++;
        }
        if (i >= n) break;

        char letra = comprimido[i]; // La letra que sigue despues del numero
        i++;

        int contador = stoi(num_str); // Convertimos el numero de texto a entero

        // Repetimos la letra 'contador' veces
        for (int j = 0; j < contador; j++)
            resultado += letra;
    }
    return resultado;
}

void ejercicio_RLE() {
    try {
        string texto, comprimido, descomprimido;

        cout << "5.1 Compresion RLE" << endl;
        cout << "Ingresa el texto: ";
        cin >> texto;

        // Validacion: el texto no puede estar vacio
        if (texto.empty()) throw runtime_error("El texto no puede estar vacio.");

        comprimido    = comprimir_RLE(texto);
        descomprimido = descomprimir_RLE(comprimido);

        cout << "Texto original:      " << texto << endl;
        cout << "Texto comprimido:    " << comprimido << endl;
        cout << "Texto descomprimido: " << descomprimido << endl;

        // Verificamos que al descomprimir obtenemos exactamente el texto original
        if (texto == descomprimido)
            cout << "Verificacion exitosa: el texto es identico al original." << endl;
        else
            cout << "Error: el texto no coincide." << endl;

    } catch (exception& e) {
        cout << "Error en RLE: " << e.what() << endl;
    }
}


// 5.2 COMPRESION LZ78

// Cada entrada del diccionario guarda de donde viene la frase y que caracter la extiende
struct EntradaDiccionario {
    int  prefijo;   // Indice de la frase anterior (0 significa cadena vacia)
    char caracter;  // Caracter nuevo que se agrega a esa frase
};

// Cada par de salida del algoritmo: indice del prefijo + caracter nuevo
struct Par {
    int  indice;
    char caracter;
};

// Funcion recursiva que reconstruye una frase completa a partir de su indice en el diccionario
void reconstruir_frase(EntradaDiccionario* dicc, int idx, char* buffer, int& len) {
    if (idx == 0) { len = 0; return; } // Caso base: indice 0 es cadena vacia
    reconstruir_frase(dicc, dicc[idx - 1].prefijo, buffer, len); // Primero reconstruye el prefijo
    buffer[len++] = dicc[idx - 1].caracter;                      // Luego agrega el caracter
}

// Comprime el texto usando LZ78 y devuelve los pares generados
Par* comprimir_LZ78(const char* texto, int n, EntradaDiccionario*& dicc, int& tam_dicc, int& num_pares) {
    int capacidad_dicc  = 256; // Capacidad inicial del diccionario
    int capacidad_pares = 256; // Capacidad inicial del arreglo de pares

    // Reservamos memoria dinamica para el diccionario y los pares
    dicc       = new EntradaDiccionario[capacidad_dicc];
    Par* pares = new Par[capacidad_pares];
    tam_dicc   = 0;
    num_pares  = 0;

    int i = 0;
    while (i < n) {
        int prefijo_actual = 0; // Empezamos desde la cadena vacia
        int match = 0;          // Cuantos caracteres coinciden con una entrada del diccionario

        // Buscamos la subcadena mas larga que ya este en el diccionario
        while (i + match < n) {
            char c = texto[i + match];
            bool encontrado = false;

            for (int d = 0; d < tam_dicc; d++) {
                if (dicc[d].prefijo == prefijo_actual && dicc[d].caracter == c) {
                    prefijo_actual = d + 1; // Avanzamos al siguiente nivel del diccionario
                    match++;
                    encontrado = true;
                    break;
                }
            }
            if (!encontrado) break; // No encontramos mas coincidencias
        }

        // El caracter que extiende la frase encontrada
        char c_nuevo = (i + match < n) ? texto[i + match] : '\0';

        // Si el arreglo de pares se lleno, duplicamos su capacidad
        if (num_pares >= capacidad_pares) {
            capacidad_pares *= 2;
            Par* tmp = new Par[capacidad_pares];
            for (int k = 0; k < num_pares; k++) tmp[k] = pares[k];
            delete[] pares;
            pares = tmp;
        }
        // Emitimos el par (prefijo, caracter nuevo)
        pares[num_pares++] = {prefijo_actual, c_nuevo};

        // Si el diccionario se lleno, duplicamos su capacidad
        if (tam_dicc >= capacidad_dicc) {
            capacidad_dicc *= 2;
            EntradaDiccionario* tmp = new EntradaDiccionario[capacidad_dicc];
            for (int k = 0; k < tam_dicc; k++) tmp[k] = dicc[k];
            delete[] dicc;
            dicc = tmp;
        }
        // Agregamos la nueva entrada al diccionario
        dicc[tam_dicc++] = {prefijo_actual, c_nuevo};

        i += match + 1; // Avanzamos en el texto
    }
    return pares;
}

// Descomprime usando los pares generados durante la compresion
char* descomprimir_LZ78(Par* pares, int num_pares, int& len_resultado) {
    int capacidad_dicc = 256;
    EntradaDiccionario* dicc = new EntradaDiccionario[capacidad_dicc];
    int tam_dicc = 0;

    int capacidad_res = 1024;
    char* resultado = new char[capacidad_res]; // Arreglo donde guardamos el texto recuperado
    len_resultado = 0;

    char buffer[512]; // Buffer temporal para reconstruir cada frase

    for (int p = 0; p < num_pares; p++) {
        int  idx = pares[p].indice;
        char c   = pares[p].caracter;

        // Reconstruimos la frase del prefijo y le agregamos el caracter nuevo
        int len_buf = 0;
        reconstruir_frase(dicc, idx, buffer, len_buf);
        buffer[len_buf++] = c;

        // Si el resultado se queda sin espacio, duplicamos su capacidad
        while (len_resultado + len_buf >= capacidad_res) {
            capacidad_res *= 2;
            char* tmp = new char[capacidad_res];
            for (int k = 0; k < len_resultado; k++) tmp[k] = resultado[k];
            delete[] resultado;
            resultado = tmp;
        }

        // Copiamos la frase reconstruida al resultado final
        for (int k = 0; k < len_buf; k++) resultado[len_resultado++] = buffer[k];

        // Expandimos el diccionario si es necesario
        if (tam_dicc >= capacidad_dicc) {
            capacidad_dicc *= 2;
            EntradaDiccionario* tmp = new EntradaDiccionario[capacidad_dicc];
            for (int k = 0; k < tam_dicc; k++) tmp[k] = dicc[k];
            delete[] dicc;
            dicc = tmp;
        }
        // Agregamos la nueva entrada al diccionario de descompresion
        dicc[tam_dicc++] = {idx, c};
    }

    resultado[len_resultado] = '\0'; // Terminamos el string con caracter nulo
    delete[] dicc;
    return resultado;
}

void ejercicio_LZ78() {
    try {
        cout << "5.2 Compresion LZ78" << endl;
        cout << "Ingresa el texto: ";
        string entrada;
        cin >> entrada;

        if (entrada.empty()) throw runtime_error("El texto no puede estar vacio.");

        const char* texto = entrada.c_str(); // Convertimos string a arreglo de char
        int n = entrada.length();

        EntradaDiccionario* dicc = nullptr;
        int tam_dicc  = 0;
        int num_pares = 0;

        Par* pares = comprimir_LZ78(texto, n, dicc, tam_dicc, num_pares);

        // Mostramos los pares generados por el algoritmo
        cout << "\nPares generados (indice, caracter):" << endl;
        for (int i = 0; i < num_pares; i++)
            cout << "  (" << pares[i].indice << ", " << pares[i].caracter << ")" << endl;

        // Mostramos el diccionario construido durante la compresion
        cout << "\nDiccionario construido:" << endl;
        for (int i = 0; i < tam_dicc; i++)
            cout << "  " << (i+1) << " -> prefijo:" << dicc[i].prefijo << " + '" << dicc[i].caracter << "'" << endl;

        // Descomprimimos para verificar
        int len_resultado = 0;
        char* resultado = descomprimir_LZ78(pares, num_pares, len_resultado);

        cout << "\nTexto original:      " << texto << endl;
        cout << "Texto descomprimido: " << resultado << endl;

        if (entrada == string(resultado))
            cout << "Verificacion exitosa: el texto es identico al original." << endl;
        else
            cout << "Error: el texto no coincide." << endl;

        // Liberamos la memoria dinamica que reservamos
        delete[] pares;
        delete[] dicc;
        delete[] resultado;

    } catch (exception& e) {
        cout << "Error en LZ78: " << e.what() << endl;
    }
}


// 5.3 ENCRIPTACION

// Rota los bits de un byte hacia la izquierda n posiciones
// Los bits que salen por la izquierda se reinsertan por la derecha
unsigned char rotar_izquierda(unsigned char byte, int n) {
    n = n % 8; // Nos aseguramos que n este entre 0 y 7
    return (byte << n) | (byte >> (8 - n));
}

// Rota los bits de un byte hacia la derecha n posiciones (operacion inversa)
unsigned char rotar_derecha(unsigned char byte, int n) {
    n = n % 8;
    return (byte >> n) | (byte << (8 - n));
}

// Encripta un byte: primero rota sus bits, luego aplica XOR con la clave K
unsigned char encriptar_byte(unsigned char byte, int n, unsigned char K) {
    return rotar_izquierda(byte, n) ^ K;
}

// Desencripta un byte: primero deshace el XOR, luego deshace la rotacion
unsigned char desencriptar_byte(unsigned char byte_enc, int n, unsigned char K) {
    return rotar_derecha(byte_enc ^ K, n);
}

// Muestra los 8 bits de un byte en pantalla (de mayor a menor peso)
void mostrar_bits(unsigned char byte) {
    for (int i = 7; i >= 0; i--)
        cout << ((byte >> i) & 1);
}

void ejercicio_encriptacion() {
    try {
        cout << "5.3 Encriptacion" << endl;

        string texto;
        int n, K_int;

        cout << "Ingresa el texto a encriptar: ";
        cin >> texto;
        if (texto.empty()) throw runtime_error("El texto no puede estar vacio.");

        cout << "Ingresa el valor de rotacion n (1-7): ";
        cin >> n;
        if (n < 1 || n > 7) throw runtime_error("El valor de n debe estar entre 1 y 7.");

        cout << "Ingresa la clave K (0-255): ";
        cin >> K_int;
        if (K_int < 0 || K_int > 255) throw runtime_error("La clave K debe estar entre 0 y 255.");

        unsigned char K = (unsigned char)K_int; // Convertimos la clave a un byte

        int len = texto.length();

        // Reservamos memoria para guardar los bytes encriptados y desencriptados
        unsigned char* encriptado    = new unsigned char[len];
        unsigned char* desencriptado = new unsigned char[len + 1]; // +1 para el caracter nulo

        cout << "\nProceso byte a byte:" << endl;
        for (int i = 0; i < len; i++) {
            unsigned char original = (unsigned char)texto[i];
            encriptado[i] = encriptar_byte(original, n, K);

            // Mostramos los bits antes y despues de encriptar
            cout << "'" << texto[i] << "': ";
            mostrar_bits(original);
            cout << " -> encriptado: ";
            mostrar_bits(encriptado[i]);
            cout << endl;
        }

        // Desencriptamos para verificar que el proceso es reversible
        for (int i = 0; i < len; i++)
            desencriptado[i] = desencriptar_byte(encriptado[i], n, K);
        desencriptado[len] = '\0'; // Terminamos el arreglo como string

        cout << "\nTexto original:      " << texto << endl;
        cout << "Texto desencriptado: " << (char*)desencriptado << endl;

        if (texto == string((char*)desencriptado))
            cout << "Verificacion exitosa: el texto es identico al original." << endl;
        else
            cout << "Error: el texto no coincide." << endl;

        // Liberamos la memoria reservada
        delete[] encriptado;
        delete[] desencriptado;

    } catch (exception& e) {
        cout << "Error en encriptacion: " << e.what() << endl;
    }
}


// 5.4 INTEGRACION

void ejercicio_integracion() {
    try {
        cout << "5.4 Integracion completa" << endl;

        // Leemos el texto desde un archivo
        string nombre_archivo;
        cout << "Ingresa el nombre del archivo de entrada (ej: texto.txt): ";
        cin >> nombre_archivo;

        ifstream archivo_entrada(nombre_archivo);
        if (!archivo_entrada.is_open())
            throw runtime_error("No se pudo abrir el archivo: " + nombre_archivo);

        string texto = "", linea;
        while (getline(archivo_entrada, linea))
            texto += linea; // Leemos linea por linea y las unimos
        archivo_entrada.close();

        if (texto.empty()) throw runtime_error("El archivo esta vacio.");
        cout << "Texto leido: " << texto << endl;

        // El usuario elige el metodo de compresion
        int metodo;
        cout << "\n1. RLE   2. LZ78\nOpcion: ";
        cin >> metodo;
        if (metodo != 1 && metodo != 2) throw runtime_error("Metodo invalido.");

        // Pedimos los parametros de encriptacion
        int n, K_int;
        cout << "Valor de rotacion n (1-7): ";
        cin >> n;
        if (n < 1 || n > 7) throw runtime_error("Valor de n invalido.");
        cout << "Clave K (0-255): ";
        cin >> K_int;
        if (K_int < 0 || K_int > 255) throw runtime_error("Clave K invalida.");
        unsigned char K = (unsigned char)K_int;

        string texto_final = "";

        if (metodo == 1) {
            // Comprimimos con RLE
            string comprimido = comprimir_RLE(texto);
            cout << "Comprimido: " << comprimido << endl;

            int len = comprimido.length();
            unsigned char* enc = new unsigned char[len];

            // Encriptamos cada byte del texto comprimido
            for (int i = 0; i < len; i++)
                enc[i] = encriptar_byte((unsigned char)comprimido[i], n, K);

            cout << "Encriptado (bytes): ";
            for (int i = 0; i < len; i++) cout << (int)enc[i] << " ";
            cout << endl;

            // Desencriptamos para recuperar el texto comprimido
            string comp_recuperado = "";
            for (int i = 0; i < len; i++)
                comp_recuperado += (char)desencriptar_byte(enc[i], n, K);

            // Descomprimimos para recuperar el texto original
            texto_final = descomprimir_RLE(comp_recuperado);
            delete[] enc;

        } else {
            // Comprimimos con LZ78
            const char* cstr = texto.c_str();
            int nt = texto.length();
            EntradaDiccionario* dicc = nullptr;
            int tam_dicc = 0, num_pares = 0;
            Par* pares = comprimir_LZ78(cstr, nt, dicc, tam_dicc, num_pares);
            cout << "Pares generados: " << num_pares << endl;

            // Encriptamos los indices y caracteres de cada par
            unsigned char* enc_idx = new unsigned char[num_pares];
            unsigned char* enc_chr = new unsigned char[num_pares];
            for (int i = 0; i < num_pares; i++) {
                enc_idx[i] = encriptar_byte((unsigned char)pares[i].indice, n, K);
                enc_chr[i] = encriptar_byte((unsigned char)pares[i].caracter, n, K);
            }
            cout << "Pares encriptados." << endl;

            // Desencriptamos los pares
            Par* pares_dec = new Par[num_pares];
            for (int i = 0; i < num_pares; i++) {
                pares_dec[i].indice   = (int)desencriptar_byte(enc_idx[i], n, K);
                pares_dec[i].caracter = (char)desencriptar_byte(enc_chr[i], n, K);
            }

            // Descomprimimos con LZ78 para recuperar el texto original
            int len_res = 0;
            char* resultado = descomprimir_LZ78(pares_dec, num_pares, len_res);
            texto_final = string(resultado);

            // Liberamos toda la memoria dinamica usada
            delete[] enc_idx;
            delete[] enc_chr;
            delete[] pares_dec;
            delete[] pares;
            delete[] dicc;
            delete[] resultado;
        }

        // Guardamos el texto recuperado en un archivo de salida
        ofstream archivo_salida("salida.txt");
        if (!archivo_salida.is_open())
            throw runtime_error("No se pudo crear el archivo de salida.");
        archivo_salida << texto_final;
        archivo_salida.close();

        cout << "\nTexto original: " << texto << endl;
        cout << "Texto final:    " << texto_final << endl;

        if (texto == texto_final)
            cout << "Verificacion exitosa: el texto final coincide con el original." << endl;
        else
            cout << "Error: los textos no coinciden." << endl;

        cout << "Resultado guardado en salida.txt" << endl;

    } catch (exception& e) {
        cout << "Error en integracion: " << e.what() << endl;
    }
}


int main() {

    ejercicio_LZ78();
    return 0;
}
