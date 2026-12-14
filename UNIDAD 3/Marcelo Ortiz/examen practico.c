#include <stdio.h>   /* Entrada y salida estandar (printf, fgets, getchar) */
#include <stdlib.h>  /* Utilidades estandar (atoi) */
#include <string.h>  /* Funciones de cadenas (strcmp, strcpy, strcat, strstr, strcspn, strlen) */
#include <ctype.h>   /* Clasificacion de caracteres (isdigit) */

#define MAX_ESTUDIANTES 30
#define TAM_ID 10
#define TAM_TEXTO 50
#define TAM_DIRECCION 120
#define TAM_RESIDENCIA 60

/* Estructura principal con los cinco datos de cada estudiante */
typedef struct {
    char id[TAM_ID];                  /* ID institucional de 9 caracteres (ej. L00007077) */
    char apellidos[TAM_TEXTO];        /* Apellidos del estudiante */
    char nombres[TAM_TEXTO];          /* Nombres del estudiante */
    char direccion[TAM_DIRECCION];    /* Direccion con posibles espacios */
    char residencia[TAM_RESIDENCIA];  /* Lugar de residencia (ej. Sangolqui) */
} Estudiante;

/* Prototipos de funciones */
void limpiarBuffer(void);
void leerCadena(char *destino, int tam, const char *mensaje);
int leerOpcion(const char *mensaje);
int validarID(char *id);
int buscarPorId(const Estudiante lista[], int total, const char *idBuscado);
void mostrarEstudiante(const Estudiante *est, int indice);
void ingresarEstudiante(Estudiante lista[], int *total);
void consultarEstudiante(const Estudiante lista[], int total);
void modificarEstudiante(Estudiante lista[], int total);
void eliminarEstudiante(Estudiante lista[], int *total);
void listarEstudiantes(const Estudiante lista[], int total);
void buscarPorResidencia(const Estudiante lista[], int total);
void mostrarMenu(void);

int main(void) {
    Estudiante estudiantes[MAX_ESTUDIANTES];
    int totalEstudiantes = 0;
    int opcion;

    do {
        mostrarMenu();
        opcion = leerOpcion("Seleccione una opcion: ");

        switch (opcion) {
            case 1:
                ingresarEstudiante(estudiantes, &totalEstudiantes);
                break;
            case 2:
                consultarEstudiante(estudiantes, totalEstudiantes);
                break;
            case 3:
                modificarEstudiante(estudiantes, totalEstudiantes);
                break;
            case 4:
                eliminarEstudiante(estudiantes, &totalEstudiantes);
                break;
            case 5:
                listarEstudiantes(estudiantes, totalEstudiantes);
                break;
            case 6:
                buscarPorResidencia(estudiantes, totalEstudiantes);
                break;
            case 0:
                printf("\nSaliendo del sistema.\n");
                break;
            default:
                printf("\nOpcion invalida. Intente nuevamente.\n");
                break;
        }
    } while (opcion != 0);

    return 0;
}

/* Recibe: nada.
   Realiza: limpia los caracteres restantes en stdin hasta encontrar '\n' o EOF. */
void limpiarBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* Descartar caracteres sobrantes */
    }
}

/* lee texto . */
void leerCadena(char *destino, int tam, const char *mensaje) {
    do {
        printf("%s", mensaje);
        if (fgets(destino, tam, stdin) != NULL) {
            if (strchr(destino, '\n') == NULL) {
                limpiarBuffer();
            } else {
                destino[strcspn(destino, "\n")] = '\0';
            }
        } else {
            destino[0] = '\0';
            limpiarBuffer();
        }

        if (destino[0] == '\0') {
            printf("ERROR: Este campo es obligatorio y no puede estar vacio.\n");
        }
    } while (destino[0] == '\0');
}

/*  solicitar una opcion del menu.*/
int leerOpcion(const char *mensaje) {
    char entrada[20];
    printf("%s", mensaje);
    if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
        limpiarBuffer();
        return -1;
    }
    if (strchr(entrada, '\n') == NULL) {
        limpiarBuffer();
    } else {
        entrada[strcspn(entrada, "\n")] = '\0';
    }
    if (entrada[0] == '\0') {
        return -1;
    }
    return atoi(entrada);
}

/*  verifica que tenga 9 caracteres, inicie con 'L' o 'l', contenga 8 digitos y normaliza la inicial a 'L'. */
int validarID(char *id) {
    int i;
    if (strlen(id) != 9) {
        return 0;
    }
    if (id[0] != 'L' && id[0] != 'l') {
        return 0;
    }
    for (i = 1; i < 9; i++) {
        if (!isdigit((unsigned char)id[i])) {
            return 0;
        }
    }
    id[0] = 'L';
    return 1;
}

/*
   compara cada ID almacenado  */
int buscarPorId(const Estudiante lista[], int total, const char *idBuscado) {
    int i;
    for (i = 0; i < total; i++) {
        if (strcmp(lista[i].id, idBuscado) == 0) {
            return i;
        }
    }
    return -1;
}

/*  muestra en pantalla los cinco campos del estudiante */
void mostrarEstudiante(const Estudiante *est, int indice) {
    printf("\n--- Estudiante #%d ---\n", indice + 1);
    printf("ID institucional   : %s\n", est->id);
    printf("Apellidos          : %s\n", est->apellidos);
    printf("Nombres            : %s\n", est->nombres);
    printf("Direccion          : %s\n", est->direccion);
    printf("Lugar de residencia: %s\n", est->residencia);
}

/* valida cupo, formato y no duplicado del ID  */
void ingresarEstudiante(Estudiante lista[], int *total) {
    Estudiante nuevo;

    if (*total >= MAX_ESTUDIANTES) {
        printf("\nERROR: Se alcanzo el limite maximo de %d estudiantes.\n", MAX_ESTUDIANTES);
        return;
    }

    printf("\n=== RF01: INGRESAR ESTUDIANTE ===\n");
    do {
        leerCadena(nuevo.id, TAM_ID, "Ingrese ID (ej. L00007077): ");
        if (!validarID(nuevo.id)) {
            printf("ERROR: El ID debe tener 9 caracteres (letra L seguida de 8 digitos).\n");
            nuevo.id[0] = '\0';
            continue;
        }
        if (buscarPorId(lista, *total, nuevo.id) != -1) {
            printf("ERROR: El ID %s ya esta registrado.\n", nuevo.id);
            nuevo.id[0] = '\0';
        }
    } while (nuevo.id[0] == '\0');

    leerCadena(nuevo.apellidos, TAM_TEXTO, "Ingrese apellidos: ");
    leerCadena(nuevo.nombres, TAM_TEXTO, "Ingrese nombres: ");
    leerCadena(nuevo.direccion, TAM_DIRECCION, "Ingrese direccion: ");
    leerCadena(nuevo.residencia, TAM_RESIDENCIA, "Ingrese lugar de residencia (ej. Sangolqui): ");

    strcpy(lista[*total].id, nuevo.id);
    strcpy(lista[*total].apellidos, nuevo.apellidos);
    strcpy(lista[*total].nombres, nuevo.nombres);
    strcpy(lista[*total].direccion, nuevo.direccion);
    strcpy(lista[*total].residencia, nuevo.residencia);

    (*total)++;
    printf("\nEstudiante registrado con exito.\n");
}


void consultarEstudiante(const Estudiante lista[], int total) {
    char idBuscado[TAM_ID];
    int pos;

    if (total == 0) {
        printf("\nNo hay estudiantes registrados.\n");
        return;
    }

    printf("\n=== RF02: CONSULTAR ESTUDIANTE ===\n");
    leerCadena(idBuscado, TAM_ID, "Ingrese ID a consultar (ej. L00007077): ");
    validarID(idBuscado);

    pos = buscarPorId(lista, total, idBuscado);
    if (pos == -1) {
        printf("Estudiante no encontrado.\n");
    } else {
        mostrarEstudiante(&lista[pos], pos);
    }
}

/*
   Realiza: localiza al estudiante por ID */
void modificarEstudiante(Estudiante lista[], int total) {
    char idBuscado[TAM_ID];
    char buffer[TAM_DIRECCION];
    int pos;
    int op;

    if (total == 0) {
        printf("\nNo hay estudiantes registrados.\n");
        return;
    }

    printf("\n=== RF03: MODIFICAR ESTUDIANTE ===\n");
    leerCadena(idBuscado, TAM_ID, "Ingrese ID del estudiante a modificar: ");
    validarID(idBuscado);

    pos = buscarPorId(lista, total, idBuscado);
    if (pos == -1) {
        printf("Estudiante no encontrado.\n");
        return;
    }

    do {
        mostrarEstudiante(&lista[pos], pos);
        printf("\nID fijo: %s\n", lista[pos].id);
        printf("1. Modificar apellidos\n");
        printf("2. Modificar nombres\n");
        printf("3. Reemplazar direccion\n");
        printf("4. Completar direccion (agregar texto al final)\n");
        printf("5. Modificar lugar de residencia\n");
        printf("0. Volver al menu principal\n");
        op = leerOpcion("Seleccione un campo a modificar: ");

        switch (op) {
            case 1:
                leerCadena(buffer, TAM_TEXTO, "Nuevos apellidos: ");
                strcpy(lista[pos].apellidos, buffer);
                printf("Apellidos actualizados.\n");
                break;
            case 2:
                leerCadena(buffer, TAM_TEXTO, "Nuevos nombres: ");
                strcpy(lista[pos].nombres, buffer);
                printf("Nombres actualizados.\n");
                break;
            case 3:
                leerCadena(buffer, TAM_DIRECCION, "Nueva direccion: ");
                strcpy(lista[pos].direccion, buffer);
                printf("Direccion actualizada.\n");
                break;
            case 4: {
                size_t espacioDisponible = (TAM_DIRECCION - 1) - strlen(lista[pos].direccion);
                leerCadena(buffer, TAM_DIRECCION, "Texto a agregar a la direccion (ej. , sector Centro): ");
                if (strlen(buffer) <= espacioDisponible) {
                    strcat(lista[pos].direccion, buffer);
                    printf("Direccion completada: %s\n", lista[pos].direccion);
                } else {
                    printf("ERROR: No hay espacio suficiente (%zu caracteres disponibles).\n", espacioDisponible);
                }
                break;
            }
            case 5:
                leerCadena(buffer, TAM_RESIDENCIA, "Nuevo lugar de residencia: ");
                strcpy(lista[pos].residencia, buffer);
                printf("Residencia actualizada.\n");
                break;
            case 0:
                printf("Saliendo de modificacion.\n");
                break;
            default:
                printf("Opcion invalida.\n");
                break;
        }
    } while (op != 0);
}

/*  busca por ID*/
void eliminarEstudiante(Estudiante lista[], int *total) {
    char idBuscado[TAM_ID];
    char resp[10];
    int pos;
    int i;

    if (*total == 0) {
        printf("\nNo hay estudiantes registrados.\n");
        return;
    }

    printf("\n=== RF04: ELIMINAR ESTUDIANTE ===\n");
    leerCadena(idBuscado, TAM_ID, "Ingrese ID del estudiante a eliminar: ");
    validarID(idBuscado);

    pos = buscarPorId(lista, *total, idBuscado);
    if (pos == -1) {
        printf("Estudiante no encontrado.\n");
        return;
    }

    mostrarEstudiante(&lista[pos], pos);
    leerCadena(resp, sizeof(resp), "Desea eliminar este registro? (S/N): ");

    if (resp[0] == 'S' || resp[0] == 's') {
        for (i = pos; i < (*total) - 1; i++) {
            lista[i] = lista[i + 1];
        }
        (*total)--;
        printf("Registro eliminado correctamente.\n");
    } else {
        printf("Eliminacion cancelada.\n");
    }
}

/* Recibe: arreglo de estudiantes y total de registros activos.
   Realiza: imprime todos los estudiantes almacenados actualmente en el arreglo. */
void listarEstudiantes(const Estudiante lista[], int total) {
    int i;

    if (total == 0) {
        printf("\nNo hay estudiantes registrados.\n");
        return;
    }

    printf("\n=== LISTADO DE ESTUDIANTES (%d) ===\n", total);
    for (i = 0; i < total; i++) {
        mostrarEstudiante(&lista[i], i);
    }
}

/* arreglo de estudiantes  */
void buscarPorResidencia(const Estudiante lista[], int total) {
    char subcadena[TAM_RESIDENCIA];
    int i;
    int encontrados = 0;

    if (total == 0) {
        printf("\nNo hay estudiantes registrados.\n");
        return;
    }

    printf("\n=== BUSCAR POR RESIDENCIA ===\n");
    leerCadena(subcadena, TAM_RESIDENCIA, "Ingrese residencia o subcadena a buscar (ej. Sangolqui): ");

    for (i = 0; i < total; i++) {
        if (strstr(lista[i].residencia, subcadena) != NULL) {
            mostrarEstudiante(&lista[i], i);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("No se encontraron coincidencias para \"%s\".\n", subcadena);
    }
}

/* menu */
void mostrarMenu(void) {
    printf("\n========================================\n");
    printf("        MENU DE ESTUDIANTES\n");
    printf("========================================\n");
    printf("1. Ingresar\n");
    printf("2. Consultar\n");
    printf("3. Modificar\n");
    printf("4. Eliminar\n");
    printf("5. Listar\n");
    printf("6. Buscar por residencia\n");
    printf("0. Salir\n");
    printf("========================================\n");
}
