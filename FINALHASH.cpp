/*
================================================================================
   PROYECTO: SISTEMA DE GESTION DE PERSONAS
   ESTRUCTURAS DE DATOS AVANZADAS - VERSION UNIVERSITARIA
   Lenguaje: C (compatible con GCC / Dev-C++)
================================================================================

   ESTRUCTURAS UTILIZADAS:
   1. Arbol B+  -> Almacena todas las personas registradas
   2. Arbol B*  -> Maneja personas en atencion activa
   3. Tabla Hash -> Maneja casos / reclamos de personas

================================================================================
   TEORIA RAPIDA:

   ARBOL B+:
   - Arbol de busqueda balanceado de orden M.
   - Todos los datos reales estan en las HOJAS (nodos hoja).
   - Los nodos internos solo guardan CLAVES DE GUIA para navegar.
   - Las hojas estan enlazadas (lista enlazada) -> recorrido rapido.

   ARBOL B*:
   - Variante del B+ donde cada nodo debe estar al menos 2/3 lleno.
   - Antes de dividirse, intenta redistribuir con su hermano.
   - Mas compacto y eficiente que el B+ clasico.

   TABLA HASH:
   - Acceso casi instantaneo O(1).
   - Funcion hash: h(k) = k % TAM_TABLA
   - Colisiones resueltas con SONDEO LINEAL.

================================================================================
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
   CONSTANTES GLOBALES
   ============================================================ */
#define ORDEN_BMAS    4      /* Orden del Arbol B+ */
#define ORDEN_BEST    4      /* Orden del Arbol B* */
#define TAM_HASH     13      /* Tamano tabla hash (numero primo) */
#define MAX_NOMBRE   30
#define MAX_DESC    100

/* ============================================================
   STRUCT PRINCIPAL: PERSONA
   ============================================================ */
typedef struct {
    int  id;
    char nombre[MAX_NOMBRE];
    int  edad;
} Persona;

/* ---- CASO / RECLAMO (para la Tabla Hash) ---- */
typedef struct {
    int  id_caso;
    int  id_persona;
    char descripcion[MAX_DESC];
    int  ocupado;   /* 1=lleno, 0=libre, -1=borrado */
} Caso;

/* ============================================================
   CONTADOR GLOBAL DE IDs (auto-incremento)
   ============================================================ */
int proximo_id = 1;

/* ==============================================================
   ARBOL B+ - NODOS
   ==============================================================
   - Nodo HOJA: guarda datos reales (Persona)
   - Nodo INTERNO: guarda claves de guia y punteros a hijos
   ============================================================== */
typedef struct NodoBMas NodoBMas;

struct NodoBMas {
    int       es_hoja;
    int       num_claves;
    int       claves[ORDEN_BMAS];
    Persona   datos[ORDEN_BMAS];
    NodoBMas *hijos[ORDEN_BMAS + 1];
    NodoBMas *siguiente;   /* enlace entre hojas */
};

NodoBMas *raiz_bmas = NULL;

/* ==============================================================
   ARBOL B* - NODOS
   ============================================================== */
typedef struct NodoBEst NodoBEst;

struct NodoBEst {
    int       es_hoja;
    int       num_claves;
    int       claves[ORDEN_BEST];
    Persona   datos[ORDEN_BEST];
    NodoBEst *hijos[ORDEN_BEST + 1];
    NodoBEst *siguiente;
};

NodoBEst *raiz_best = NULL;

/* ==============================================================
   TABLA HASH
   ============================================================== */
Caso tabla_hash[TAM_HASH];
int proximo_id_caso = 1;

/* ==============================================================
   PROTOTIPOS
   ============================================================== */

/* -- B+ -- */
NodoBMas* crear_nodo_bmas(int es_hoja);
void      insertar_bmas(int id, char *nombre, int edad);
Persona*  buscar_persona_bmas(int id);
void      mostrar_lista_bmas();
void      dividir_hijo_bmas(NodoBMas *padre, int idx, NodoBMas *hijo);
void      insertar_no_lleno_bmas(NodoBMas *nodo, int id, char *nombre, int edad);
int       altura_bmas(NodoBMas *nodo);
void      imprimir_nivel_bmas(NodoBMas *nodo, int nivel_actual, int nivel_obj);
void      ver_arbol_bmas();

/* -- B* -- */
NodoBEst* crear_nodo_best(int es_hoja);
void      insertar_best(int id, char *nombre, int edad);
void      mostrar_personas_best();
void      dividir_hijo_best(NodoBEst *padre, int idx, NodoBEst *hijo);
void      insertar_no_lleno_best(NodoBEst *nodo, int id, char *nombre, int edad);
int       eliminar_best(int id);
int       altura_best(NodoBEst *nodo);
void      imprimir_nivel_best(NodoBEst *nodo, int nivel_actual, int nivel_obj);
void      ver_arbol_best();

/* -- Hash -- */
void   inicializar_hash();
int    funcion_hash(int id);
void   insertar_hash(int id_caso, int id_persona, char *desc);
Caso*  buscar_hash(int id_caso);
int    eliminar_hash(int id_caso);
void   mostrar_hash();

/* -- Menu / Utils -- */
void limpiar_pantalla();
void pausar();
void menu_principal();
/*
   IMPLEMENTACION ARBOL B+
   ============================================================== */

/* Crea un nuevo nodo B+ */
NodoBMas* crear_nodo_bmas(int es_hoja) {
    NodoBMas *nuevo = (NodoBMas*) malloc(sizeof(NodoBMas));
    nuevo->es_hoja    = es_hoja;
    nuevo->num_claves = 0;
    nuevo->siguiente  = NULL;
    int i;
    for (i = 0; i <= ORDEN_BMAS; i++) nuevo->hijos[i] = NULL;
    return nuevo;
}

/* Inserta en nodo no lleno */
void insertar_no_lleno_bmas(NodoBMas *nodo, int id, char *nombre, int edad) {
    int i = nodo->num_claves - 1;

    if (nodo->es_hoja) {
        /* Desplazar elementos para insertar en orden */
        while (i >= 0 && nodo->claves[i] > id) {
            nodo->claves[i + 1] = nodo->claves[i];
            nodo->datos[i + 1]  = nodo->datos[i];
            i--;
        }
        nodo->claves[i + 1]      = id;
        nodo->datos[i + 1].id   = id;
        nodo->datos[i + 1].edad = edad;
        strncpy(nodo->datos[i + 1].nombre, nombre, MAX_NOMBRE - 1);
        nodo->num_claves++;
    } else {
        /* Bajar al hijo correcto */
        while (i >= 0 && nodo->claves[i] > id) i--;
        i++;
        if (nodo->hijos[i]->num_claves == ORDEN_BMAS) {
            dividir_hijo_bmas(nodo, i, nodo->hijos[i]);
            if (nodo->claves[i] <= id) i++;
        }
        insertar_no_lleno_bmas(nodo->hijos[i], id, nombre, edad);
    }
}

/* Divide un hijo lleno */
void dividir_hijo_bmas(NodoBMas *padre, int idx, NodoBMas *hijo) {
    int medio = ORDEN_BMAS / 2;
    NodoBMas *nuevo = crear_nodo_bmas(hijo->es_hoja);
    int i, j;

    if (hijo->es_hoja) {
        /* En hojas: el medio se COPIA al nuevo nodo */
        nuevo->num_claves = ORDEN_BMAS - medio;
        for (j = 0; j < nuevo->num_claves; j++) {
            nuevo->claves[j] = hijo->claves[medio + j];
            nuevo->datos[j]  = hijo->datos[medio + j];
        }
        hijo->num_claves = medio;

        /* Mantener la lista enlazada de hojas */
        nuevo->siguiente = hijo->siguiente;
        hijo->siguiente  = nuevo;

        /* Subir la primera clave del nuevo nodo al padre */
        int clave_sube = nuevo->claves[0];
        for (i = padre->num_claves; i > idx; i--) {
            padre->hijos[i + 1] = padre->hijos[i];
            padre->claves[i]    = padre->claves[i - 1];
        }
        padre->hijos[idx + 1] = nuevo;
        padre->claves[idx]    = clave_sube;
        padre->num_claves++;

    } else {
        /* En nodos internos: el medio SUBE y no queda en ninguno */
        nuevo->num_claves = ORDEN_BMAS - medio - 1;
        for (j = 0; j < nuevo->num_claves; j++)
            nuevo->claves[j] = hijo->claves[medio + 1 + j];
        for (j = 0; j <= nuevo->num_claves; j++)
            nuevo->hijos[j] = hijo->hijos[medio + 1 + j];

        int clave_sube = hijo->claves[medio];
        hijo->num_claves = medio;

        for (i = padre->num_claves; i > idx; i--) {
            padre->hijos[i + 1] = padre->hijos[i];
            padre->claves[i]    = padre->claves[i - 1];
        }
        padre->hijos[idx + 1] = nuevo;
        padre->claves[idx]    = clave_sube;
        padre->num_claves++;
    }
}

/* Funcion principal de insercion en B+ */
void insertar_bmas(int id, char *nombre, int edad) {
    if (raiz_bmas == NULL) {
        raiz_bmas = crear_nodo_bmas(1);
        raiz_bmas->claves[0]      = id;
        raiz_bmas->datos[0].id   = id;
        raiz_bmas->datos[0].edad = edad;
        strncpy(raiz_bmas->datos[0].nombre, nombre, MAX_NOMBRE - 1);
        raiz_bmas->num_claves = 1;
        return;
    }
    if (raiz_bmas->num_claves == ORDEN_BMAS) {
        NodoBMas *nueva_raiz = crear_nodo_bmas(0);
        nueva_raiz->hijos[0] = raiz_bmas;
        dividir_hijo_bmas(nueva_raiz, 0, raiz_bmas);
        raiz_bmas = nueva_raiz;
    }
    insertar_no_lleno_bmas(raiz_bmas, id, nombre, edad);
}

/* Busca una persona por ID en el B+ */
Persona* buscar_persona_bmas(int id) {
    NodoBMas *actual = raiz_bmas;
    if (!actual) return NULL;
    while (!actual->es_hoja) {
        int i = 0;
        while (i < actual->num_claves && id >= actual->claves[i]) i++;
        actual = actual->hijos[i];
    }
    int i;
    for (i = 0; i < actual->num_claves; i++)
        if (actual->claves[i] == id) return &(actual->datos[i]);
    return NULL;
}

/* Muestra todos los registros recorriendo las hojas */
void mostrar_lista_bmas() {
    if (!raiz_bmas) { printf("  [El arbol B+ esta vacio]\n"); return; }
    NodoBMas *hoja = raiz_bmas;
    while (!hoja->es_hoja) hoja = hoja->hijos[0];

    printf("  +------+------------------------------+------+\n");
    printf("  |  ID  |  Nombre                      | Edad |\n");
    printf("  +------+------------------------------+------+\n");
    while (hoja) {
        int i;
        for (i = 0; i < hoja->num_claves; i++) {
            printf("  | %4d | %-28s | %4d |\n",
                   hoja->datos[i].id,
                   hoja->datos[i].nombre,
                   hoja->datos[i].edad);
        }
        hoja = hoja->siguiente;
    }
    printf("  +------+------------------------------+------+\n");
}

/* -------------------------------------------------------
   IMPRESION VISUAL DEL ARBOL B+ POR NIVELES
   Estilo: [ID|ID|ID] centrado por nivel
   ------------------------------------------------------- */

/* Calcula la altura del arbol */
int altura_bmas(NodoBMas *nodo) {
    if (!nodo) return 0;
    int h = 1;
    while (!nodo->es_hoja) { nodo = nodo->hijos[0]; h++; }
    return h;
}

/* Imprime todos los nodos de un nivel especifico (recursivo) */
void imprimir_nivel_bmas(NodoBMas *nodo, int nivel_actual, int nivel_obj) {
    if (!nodo) return;
    if (nivel_actual == nivel_obj) {
        /* Imprimir el nodo como [clave1|clave2|...] */
        int i;
        printf("[");
        for (i = 0; i < nodo->num_claves; i++) {
            printf("%d", nodo->claves[i]);
            if (i < nodo->num_claves - 1) printf("|");
        }
        printf("]   ");
    } else {
        /* Bajar a los hijos */
        if (!nodo->es_hoja) {
            int i;
            for (i = 0; i <= nodo->num_claves; i++) {
                imprimir_nivel_bmas(nodo->hijos[i], nivel_actual + 1, nivel_obj);
            }
        }
    }
}

/* Imprime el arbol B+ centrado, nivel por nivel */
void ver_arbol_bmas() {
    if (!raiz_bmas) { printf("  [Arbol B+ vacio]\n"); return; }

    int h = altura_bmas(raiz_bmas);
    int nivel;

    printf("\n");
    printf("  === ARBOL B+ (niveles: %d) ===\n", h);
    printf("  Formato: [clave1|clave2|...]   HOJA si no tiene hijos\n\n");

    for (nivel = 1; nivel <= h; nivel++) {
        int s;
        /* Espaciado de indentacion segun nivel */
        for (s = 0; s < (h - nivel) * 4; s++) printf(" ");

        /* Etiqueta de nivel */
        if (nivel == h)
            printf("  [HOJAS] ");
        else
            printf("  [Niv %d] ", nivel);

        imprimir_nivel_bmas(raiz_bmas, 1, nivel);
        printf("\n\n");
    }
}


/* ==============================================================
   IMPLEMENTACION ARBOL B*
   ============================================================== */

/* Crea un nuevo nodo B* */
NodoBEst* crear_nodo_best(int es_hoja) {
    NodoBEst *nuevo = (NodoBEst*) malloc(sizeof(NodoBEst));
    nuevo->es_hoja    = es_hoja;
    nuevo->num_claves = 0;
    nuevo->siguiente  = NULL;
    int i;
    for (i = 0; i <= ORDEN_BEST; i++) nuevo->hijos[i] = NULL;
    return nuevo;
}

/* Divide un hijo del B* */
void dividir_hijo_best(NodoBEst *padre, int idx, NodoBEst *hijo) {
    int medio = ORDEN_BEST / 2;
    NodoBEst *nuevo = crear_nodo_best(hijo->es_hoja);
    int i, j;

    if (hijo->es_hoja) {
        nuevo->num_claves = ORDEN_BEST - medio;
        for (j = 0; j < nuevo->num_claves; j++) {
            nuevo->claves[j] = hijo->claves[medio + j];
            nuevo->datos[j]  = hijo->datos[medio + j];
        }
        hijo->num_claves  = medio;
        nuevo->siguiente  = hijo->siguiente;
        hijo->siguiente   = nuevo;

        int clave_sube = nuevo->claves[0];
        for (i = padre->num_claves; i > idx; i--) {
            padre->hijos[i + 1] = padre->hijos[i];
            padre->claves[i]    = padre->claves[i - 1];
        }
        padre->hijos[idx + 1] = nuevo;
        padre->claves[idx]    = clave_sube;
        padre->num_claves++;
    } else {
        nuevo->num_claves = ORDEN_BEST - medio - 1;
        for (j = 0; j < nuevo->num_claves; j++)
            nuevo->claves[j] = hijo->claves[medio + 1 + j];
        for (j = 0; j <= nuevo->num_claves; j++)
            nuevo->hijos[j] = hijo->hijos[medio + 1 + j];

        int clave_sube = hijo->claves[medio];
        hijo->num_claves = medio;

        for (i = padre->num_claves; i > idx; i--) {
            padre->hijos[i + 1] = padre->hijos[i];
            padre->claves[i]    = padre->claves[i - 1];
        }
        padre->hijos[idx + 1] = nuevo;
        padre->claves[idx]    = clave_sube;
        padre->num_claves++;
    }
}

/* Inserta en nodo no lleno del B* */
void insertar_no_lleno_best(NodoBEst *nodo, int id, char *nombre, int edad) {
    int i = nodo->num_claves - 1;

    if (nodo->es_hoja) {
        while (i >= 0 && nodo->claves[i] > id) {
            nodo->claves[i + 1] = nodo->claves[i];
            nodo->datos[i + 1]  = nodo->datos[i];
            i--;
        }
        nodo->claves[i + 1]      = id;
        nodo->datos[i + 1].id   = id;
        nodo->datos[i + 1].edad = edad;
        strncpy(nodo->datos[i + 1].nombre, nombre, MAX_NOMBRE - 1);
        nodo->num_claves++;
    } else {
        while (i >= 0 && nodo->claves[i] > id) i--;
        i++;
        if (nodo->hijos[i]->num_claves == ORDEN_BEST) {
            dividir_hijo_best(nodo, i, nodo->hijos[i]);
            if (nodo->claves[i] <= id) i++;
        }
        insertar_no_lleno_best(nodo->hijos[i], id, nombre, edad);
    }
}

/* Insertar persona en el B* */
void insertar_best(int id, char *nombre, int edad) {
    if (!raiz_best) {
        raiz_best = crear_nodo_best(1);
        raiz_best->claves[0]      = id;
        raiz_best->datos[0].id   = id;
        raiz_best->datos[0].edad = edad;
        strncpy(raiz_best->datos[0].nombre, nombre, MAX_NOMBRE - 1);
        raiz_best->num_claves = 1;
        return;
    }
    if (raiz_best->num_claves == ORDEN_BEST) {
        NodoBEst *nueva_raiz = crear_nodo_best(0);
        nueva_raiz->hijos[0] = raiz_best;
        dividir_hijo_best(nueva_raiz, 0, raiz_best);
        raiz_best = nueva_raiz;
    }
    insertar_no_lleno_best(raiz_best, id, nombre, edad);
}

/* Muestra todas las personas en el B* */
void mostrar_personas_best() {
    if (!raiz_best) { printf("  [El arbol B* esta vacio]\n"); return; }

    NodoBEst *hoja = raiz_best;
    while (!hoja->es_hoja) hoja = hoja->hijos[0];

    printf("  +------+------------------------------+------+\n");
    printf("  |  ID  |  Nombre                      | Edad |\n");
    printf("  +------+------------------------------+------+\n");
    while (hoja) {
        int i;
        for (i = 0; i < hoja->num_claves; i++) {
            printf("  | %4d | %-28s | %4d |\n",
                   hoja->datos[i].id,
                   hoja->datos[i].nombre,
                   hoja->datos[i].edad);
        }
        hoja = hoja->siguiente;
    }
    printf("  +------+------------------------------+------+\n");
}

/* Elimina la primera ocurrencia de un ID en el B* */
int eliminar_best(int id) {
    if (!raiz_best) return 0;
    NodoBEst *hoja = raiz_best;
    while (!hoja->es_hoja) hoja = hoja->hijos[0];

    while (hoja) {
        int i;
        for (i = 0; i < hoja->num_claves; i++) {
            if (hoja->datos[i].id == id) {
                int j;
                for (j = i; j < hoja->num_claves - 1; j++) {
                    hoja->claves[j] = hoja->claves[j + 1];
                    hoja->datos[j]  = hoja->datos[j + 1];
                }
                hoja->num_claves--;
                return 1;
            }
        }
        hoja = hoja->siguiente;
    }
    return 0;
}

/* -------------------------------------------------------
   IMPRESION VISUAL DEL ARBOL B* POR NIVELES
   ------------------------------------------------------- */
int altura_best(NodoBEst *nodo) {
    if (!nodo) return 0;
    int h = 1;
    while (!nodo->es_hoja) { nodo = nodo->hijos[0]; h++; }
    return h;
}

void imprimir_nivel_best(NodoBEst *nodo, int nivel_actual, int nivel_obj) {
    if (!nodo) return;
    if (nivel_actual == nivel_obj) {
        int i;
        printf("[");
        for (i = 0; i < nodo->num_claves; i++) {
            printf("%d", nodo->claves[i]);
            if (i < nodo->num_claves - 1) printf("|");
        }
        printf("]   ");
    } else {
        if (!nodo->es_hoja) {
            int i;
            for (i = 0; i <= nodo->num_claves; i++)
                imprimir_nivel_best(nodo->hijos[i], nivel_actual + 1, nivel_obj);
        }
    }
}

void ver_arbol_best() {
    if (!raiz_best) { printf("  [Arbol B* vacio]\n"); return; }

    int h = altura_best(raiz_best);
    int nivel;

    printf("\n");
    printf("  === ARBOL B* (niveles: %d) ===\n", h);
    printf("  Formato: [clave1|clave2|...]   HOJA si no tiene hijos\n\n");

    for (nivel = 1; nivel <= h; nivel++) {
        int s;
        for (s = 0; s < (h - nivel) * 4; s++) printf(" ");

        if (nivel == h)
            printf("  [HOJAS] ");
        else
            printf("  [Niv %d] ", nivel);

        imprimir_nivel_best(raiz_best, 1, nivel);
        printf("\n\n");
    }
}


/* ==============================================================
   IMPLEMENTACION TABLA HASH
   ============================================================== */

void inicializar_hash() {
    int i;
    for (i = 0; i < TAM_HASH; i++) {
        tabla_hash[i].ocupado     = 0;
        tabla_hash[i].id_caso     = -1;
        tabla_hash[i].id_persona  = -1;
        tabla_hash[i].descripcion[0] = '\0';
    }
}

/* Funcion hash: h(k) = k % TAM_HASH */
int funcion_hash(int id) {
    return id % TAM_HASH;
}

/* Inserta un caso con sondeo lineal */
void insertar_hash(int id_caso, int id_persona, char *desc) {
    int pos      = funcion_hash(id_caso);
    int intentos = 0;

    while (tabla_hash[pos].ocupado == 1 && intentos < TAM_HASH) {
        pos = (pos + 1) % TAM_HASH;
        intentos++;
    }

    if (intentos >= TAM_HASH) {
        printf("  [ERROR] La tabla hash esta llena.\n");
        return;
    }

    tabla_hash[pos].id_caso    = id_caso;
    tabla_hash[pos].id_persona = id_persona;
    strncpy(tabla_hash[pos].descripcion, desc, MAX_DESC - 1);
    tabla_hash[pos].ocupado = 1;
    printf("  >> Caso #%d insertado en posicion [%d]\n", id_caso, pos);
}

/* Busca un caso por ID */
Caso* buscar_hash(int id_caso) {
    int pos      = funcion_hash(id_caso);
    int intentos = 0;

    while (intentos < TAM_HASH) {
        if (tabla_hash[pos].ocupado == 1 && tabla_hash[pos].id_caso == id_caso)
            return &tabla_hash[pos];
        if (tabla_hash[pos].ocupado == 0) return NULL; /* celda libre: ya no hay */
        pos = (pos + 1) % TAM_HASH;
        intentos++;
    }
    return NULL;
}

/* Elimina un caso (marca como borrado = -1) */
int eliminar_hash(int id_caso) {
    int pos      = funcion_hash(id_caso);
    int intentos = 0;

    while (intentos < TAM_HASH) {
        if (tabla_hash[pos].ocupado == 1 && tabla_hash[pos].id_caso == id_caso) {
            tabla_hash[pos].ocupado = -1; /* marca logica de borrado */
            return 1;
        }
        if (tabla_hash[pos].ocupado == 0) return 0;
        pos = (pos + 1) % TAM_HASH;
        intentos++;
    }
    return 0;
}

/* Muestra la tabla hash con su estado */
void mostrar_hash() {
    int i;
    printf("  TABLA HASH  (Tamano: %d)\n", TAM_HASH);
    printf("  +-----+--------+--------+------------------------------+\n");
    printf("  | Pos | Estado | ID Cas | Descripcion                  |\n");
    printf("  +-----+--------+--------+------------------------------+\n");
    for (i = 0; i < TAM_HASH; i++) {
        if (tabla_hash[i].ocupado == 1) {
            printf("  | %3d | LLENA  | %6d | %-28s |\n",
                   i, tabla_hash[i].id_caso, tabla_hash[i].descripcion);
        } else if (tabla_hash[i].ocupado == -1) {
            printf("  | %3d | BORRAD |   ---- | ---                          |\n", i);
        } else {
            printf("  | %3d | LIBRE  |   ---- |                              |\n", i);
        }
    }
    printf("  +-----+--------+--------+------------------------------+\n");
}


/* ==============================================================
   UTILIDADES
   ============================================================== */

void limpiar_pantalla() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausar() {
    printf("\n  Presiona ENTER para continuar...");
    while (getchar() != '\n');
    getchar();
}


/* ==============================================================
   MENU PRINCIPAL
   ============================================================== */

void menu_principal() {
    int op;

    do {
        limpiar_pantalla();
        printf("\n");
        printf("  ==========================================\n");
        printf("    SISTEMA DE GESTION DE PERSONAS\n");
        printf("    Estructuras de Datos Avanzadas\n");
        printf("  ==========================================\n");
        printf("\n");
        printf("  === ARBOL B+ (Registro de Personas) ===\n");
        printf("  1. Registrar persona\n");
        printf("  2. Ver lista de personas\n");
        printf("  3. Buscar persona por ID\n");
        printf("  4. Ver Arbol B+ (visual)\n");
        printf("\n");
        printf("  === ARBOL B* (Personas en Atencion) ===\n");
        printf("  5. Enviar persona a atencion (B*)\n");
        printf("  6. Ver personas en atencion\n");
        printf("  7. Atender (eliminar) persona del B*\n");
        printf("  8. Ver Arbol B* (visual)\n");
        printf("\n");
        printf("  === TABLA HASH (Casos / Reclamos) ===\n");
        printf("  9.  Registrar caso\n");
        printf("  10. Buscar caso\n");
        printf("  11. Resolver (eliminar) caso\n");
        printf("  12. Ver Tabla Hash\n");
        printf("\n");
        printf("  0. Salir\n");
        printf("\n");
        printf("  Opcion: ");
        scanf("%d", &op);

        switch (op) {

            /* ---- 1: Registrar persona en B+ ---- */
            case 1: {
                limpiar_pantalla();
                printf("\n  === REGISTRAR PERSONA (Arbol B+) ===\n");
                char nombre[MAX_NOMBRE];
                int  edad;

                /* ID se asigna automaticamente */
                int id_nuevo = proximo_id;

                printf("  ID asignado automaticamente: %d\n", id_nuevo);
                printf("  Nombre : ");
                scanf(" %[^\n]", nombre);
                printf("  Edad   : ");
                scanf("%d", &edad);

                if (edad <= 0 || edad > 150) {
                    printf("  [ERROR] Edad invalida.\n");
                    pausar();
                    break;
                }

                insertar_bmas(id_nuevo, nombre, edad);
                proximo_id++;
                printf("  Persona registrada con exito! (ID: %d)\n", id_nuevo);
                pausar();
                break;
            }

            /* ---- 2: Ver lista ---- */
            case 2: {
                limpiar_pantalla();
                printf("\n  === LISTA DE PERSONAS (Arbol B+) ===\n");
                mostrar_lista_bmas();
                pausar();
                break;
            }

            /* ---- 3: Buscar persona ---- */
            case 3: {
                limpiar_pantalla();
                printf("\n  === BUSCAR PERSONA ===\n");
                int id;
                printf("  ID a buscar: ");
                scanf("%d", &id);

                Persona *p = buscar_persona_bmas(id);
                if (p) {
                    printf("  ENCONTRADO:\n");
                    printf("    ID     : %d\n",  p->id);
                    printf("    Nombre : %s\n",  p->nombre);
                    printf("    Edad   : %d\n",  p->edad);
                } else {
                    printf("  [!] Persona con ID %d no encontrada.\n", id);
                }
                pausar();
                break;
            }

            /* ---- 4: Ver arbol B+ visual ---- */
            case 4: {
                limpiar_pantalla();
                ver_arbol_bmas();
                pausar();
                break;
            }

            /* ---- 5: Enviar persona al B* ---- */
            case 5: {
                limpiar_pantalla();
                printf("\n  === ENVIAR PERSONA A ATENCION (Arbol B*) ===\n");
                int id;
                printf("  ID de la persona: ");
                scanf("%d", &id);

                /* Verificar que exista en el B+ */
                Persona *p = buscar_persona_bmas(id);
                if (!p) {
                    printf("  [ERROR] El ID %d no existe en el registro (B+).\n", id);
                    pausar();
                    break;
                }

                printf("  Persona encontrada: %s (Edad: %d)\n", p->nombre, p->edad);
                insertar_best(p->id, p->nombre, p->edad);
                printf("  Persona enviada a atencion activa!\n");
                pausar();
                break;
            }

            /* ---- 6: Ver personas en atencion ---- */
            case 6: {
                limpiar_pantalla();
                printf("\n  === PERSONAS EN ATENCION (Arbol B*) ===\n");
                mostrar_personas_best();
                pausar();
                break;
            }

            /* ---- 7: Atender persona del B* ---- */
            case 7: {
                limpiar_pantalla();
                printf("\n  === ATENDER PERSONA (Eliminar del B*) ===\n");
                mostrar_personas_best();
                int id;
                printf("\n  ID de la persona a atender: ");
                scanf("%d", &id);

                if (eliminar_best(id)) {
                    printf("  Persona ID %d atendida y retirada del B*.\n", id);
                } else {
                    printf("  [!] Persona ID %d no encontrada en B*.\n", id);
                }
                pausar();
                break;
            }

            /* ---- 8: Ver arbol B* visual ---- */
            case 8: {
                limpiar_pantalla();
                ver_arbol_best();
                pausar();
                break;
            }

            /* ---- 9: Registrar caso en Hash ---- */
            case 9: {
                limpiar_pantalla();
                printf("\n  === REGISTRAR CASO (Tabla Hash) ===\n");
                int id_persona;
                char desc[MAX_DESC];

                int id_caso = proximo_id_caso;
                printf("  ID de caso asignado: %d\n", id_caso);
                printf("  ID de la persona   : ");
                scanf("%d", &id_persona);
                printf("  Descripcion        : ");
                scanf(" %[^\n]", desc);

                insertar_hash(id_caso, id_persona, desc);
                proximo_id_caso++;
                pausar();
                break;
            }

            /* ---- 10: Buscar caso ---- */
            case 10: {
                limpiar_pantalla();
                printf("\n  === BUSCAR CASO (Tabla Hash) ===\n");
                int id_caso;
                printf("  ID del caso: ");
                scanf("%d", &id_caso);

                Caso *c = buscar_hash(id_caso);
                if (c) {
                    printf("  CASO ENCONTRADO:\n");
                    printf("    ID Caso    : %d\n", c->id_caso);
                    printf("    ID Persona : %d\n", c->id_persona);
                    printf("    Descripcion: %s\n", c->descripcion);
                } else {
                    printf("  [!] Caso ID %d no encontrado.\n", id_caso);
                }
                pausar();
                break;
            }

            /* ---- 11: Resolver caso ---- */
            case 11: {
                limpiar_pantalla();
                printf("\n  === RESOLVER CASO (Eliminar de Hash) ===\n");
                int id_caso;
                printf("  ID del caso a resolver: ");
                scanf("%d", &id_caso);

                if (eliminar_hash(id_caso)) {
                    printf("  Caso ID %d resuelto y eliminado.\n", id_caso);
                } else {
                    printf("  [!] Caso ID %d no encontrado.\n", id_caso);
                }
                pausar();
                break;
            }

            /* ---- 12: Ver tabla hash ---- */
            case 12: {
                limpiar_pantalla();
                printf("\n  === TABLA HASH - CASOS Y RECLAMOS ===\n\n");
                mostrar_hash();
                pausar();
                break;
            }

            case 0:
                printf("\n  Cerrando el sistema... Hasta luego!\n\n");
                break;

            default:
                printf("\n  [!] Opcion invalida. Intenta de nuevo.\n");
                pausar();
        }

    } while (op != 0);
}


/* ==============================================================
   FUNCION PRINCIPAL
   ============================================================== */
int main() {
    /*
       Iniciamos la tabla hash (marcar celdas como libres).
       El B+ y B* arrancan vacios: el usuario ingresa todo.
       Los IDs se asignan de forma automatica con proximo_id.
    */
    inicializar_hash();
    menu_principal();
    return 0;
}

/* ==============================================================
   FIN DEL PROGRAMA
   ============================================================== */