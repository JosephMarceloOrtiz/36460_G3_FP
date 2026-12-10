#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <direct.h>

#define MAX_PRODUCTOS 100
#define DIAS_ALERTA_CADUCIDAD 7
#define CARPETA_GUARDADO "INVENTARIO"
#define ARCHIVO_GUARDADO "INVENTARIO/inventario.txt"

typedef struct {
    char codigo[20];
    char nombre[50];
    int cantidad;
    int stock_minimo;
    int dia_cad;
    int mes_cad;
    int anio_cad;
} Producto;

Producto inventario[MAX_PRODUCTOS];
int total_productos = 0;

void crearCarpetaInventario(void);
void eliminarProducto(void);

void crearCarpetaInventario(void) {
    _mkdir(CARPETA_GUARDADO);
}

void limpiarPantalla() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausarAntesDeLimpiar() {
    printf("\nPresione ENTER para continuar...");
    getchar();
    limpiarPantalla();
}

void leerCadena(const char *mensaje, char *buffer, int tam) {
    while (1) {
        printf("%s", mensaje);
        if (fgets(buffer, tam, stdin) != NULL) {
            size_t len = strlen(buffer);
            if (len > 0 && buffer[len - 1] == '\n') {
                buffer[len - 1] = '\0';
            }
            for (size_t i = 0; buffer[i]; i++) {
                if (buffer[i] == '|') buffer[i] = '/';
            }
            int start = 0;
            while (buffer[start] && isspace((unsigned char)buffer[start])) {
                start++;
            }
            if (start > 0) {
                memmove(buffer, buffer + start, strlen(buffer + start) + 1);
            }
            if (strlen(buffer) > 0) {
                return;
            }
            printf("[!] Este campo no puede quedar vacio. Intente de nuevo.\n");
        }
    }
}

int leerEnteroEnRango(const char *mensaje, int min_val, int max_val) {
    char linea[64];
    int valor;
    char extra;

    while (1) {
        printf("%s", mensaje);
        if (fgets(linea, sizeof(linea), stdin) != NULL) {
            if (sscanf(linea, " %d %c", &valor, &extra) == 1) {
                if (valor >= min_val && valor <= max_val) {
                    return valor;
                }
                printf("[!] Ingrese un numero entre %d y %d.\n", min_val, max_val);
            } else {
                printf("[!] Entrada no valida. Escriba solo un numero entero.\n");
            }
        }
    }
}

int leerConfirmacion(const char *mensaje) {
    char linea[32];
    while (1) {
        printf("%s (S/N): ", mensaje);
        if (fgets(linea, sizeof(linea), stdin) != NULL) {
            char c = 0;
            for (size_t i = 0; linea[i]; i++) {
                if (!isspace((unsigned char)linea[i])) {
                    c = (char)toupper((unsigned char)linea[i]);
                    break;
                }
            }
            if (c == 'S') return 1;
            if (c == 'N') return 0;
            printf("[!] Responda con 'S' (Si) o 'N' (No).\n");
        }
    }
}

void aMayusculas(const char *src, char *dst, size_t tam) {
    size_t i = 0;
    while (src[i] && i + 1 < tam) {
        dst[i] = (char)toupper((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

int buscarIndicePorCodigo(const char *codigo) {
    char cod_buscado[20], cod_item[20];
    aMayusculas(codigo, cod_buscado, sizeof(cod_buscado));
    for (int i = 0; i < total_productos; i++) {
        aMayusculas(inventario[i].codigo, cod_item, sizeof(cod_item));
        if (strcmp(cod_item, cod_buscado) == 0) {
            return i;
        }
    }
    return -1;
}

int esFechaValida(int d, int m, int a) {
    if (a < 2000 || a > 2100 || m < 1 || m > 12 || d < 1) return 0;
    int dias_mes[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((a % 4 == 0 && a % 100 != 0) || (a % 400 == 0)) {
        dias_mes[2] = 29;
    }
    return d <= dias_mes[m];
}

/* Funcion reutilizable para capturar y validar una fecha */
void leerFechaValida(const char *mensaje, int *dia, int *mes, int *anio) {
    char fecha_str[32];
    while (1) {
        leerCadena(mensaje, fecha_str, sizeof(fecha_str));
        int d, m, a;
        if ((sscanf(fecha_str, "%d/%d/%d", &d, &m, &a) == 3 ||
             sscanf(fecha_str, "%d %d %d", &d, &m, &a) == 3 ||
             sscanf(fecha_str, "%d-%d-%d", &d, &m, &a) == 3) &&
            esFechaValida(d, m, a)) {
            *dia = d;
            *mes = m;
            *anio = a;
            return;
        }
        printf("[!] Fecha invalida. Ejemplo: 25/12/2026\n");
    }
}

int diasHastaCaducidad(int d, int m, int a) {
    time_t ahora = time(NULL);
    struct tm *tm_actual = localtime(&ahora);

    struct tm hoy = {0};
    hoy.tm_year = tm_actual->tm_year;
    hoy.tm_mon = tm_actual->tm_mon;
    hoy.tm_mday = tm_actual->tm_mday;

    struct tm cad = {0};
    cad.tm_year = a - 1900;
    cad.tm_mon = m - 1;
    cad.tm_mday = d;

    time_t t_hoy = mktime(&hoy);
    time_t t_cad = mktime(&cad);

    return (int)(difftime(t_cad, t_hoy) / (60 * 60 * 24));
}

int guardarEnArchivo(const char *nombre_archivo, int silencioso) {
    crearCarpetaInventario();
    FILE *fp = fopen(nombre_archivo, "w");
    if (fp == NULL) {
        if (!silencioso) {
            printf("\n[ERROR] No se pudo crear o abrir '%s' para guardar.\n", nombre_archivo);
        }
        return 0;
    }

    fprintf(fp, "TOTAL|%d\n", total_productos);
    for (int i = 0; i < total_productos; i++) {
        fprintf(fp, "%s|%s|%d|%d|%d|%d|%d\n",
                inventario[i].codigo,
                inventario[i].nombre,
                inventario[i].cantidad,
                inventario[i].stock_minimo,
                inventario[i].dia_cad,
                inventario[i].mes_cad,
                inventario[i].anio_cad);
    }

    fclose(fp);
    if (!silencioso) {
        printf("\n[OK] Datos guardados en '%s' (%d producto(s)).\n", nombre_archivo, total_productos);
    }
    return 1;
}

int cargarDesdeArchivo(const char *nombre_archivo, int silencioso) {
    FILE *fp = fopen(nombre_archivo, "r");
    if (fp == NULL) {
        if (!silencioso) {
            printf("\n[INFO] No se encontro '%s'. Se iniciara un inventario nuevo.\n", nombre_archivo);
        }
        total_productos = 0;
        return 0;
    }

    char linea[256];
    int esperado = -1;
    int cargados = 0;

    if (fgets(linea, sizeof(linea), fp) == NULL || sscanf(linea, "TOTAL|%d", &esperado) != 1 ||
        esperado < 0 || esperado > MAX_PRODUCTOS) {
        if (!silencioso) {
            printf("\n[ERROR] El archivo '%s' tiene un encabezado invalido o esta danado.\n", nombre_archivo);
        }
        fclose(fp);
        return 0;
    }

    while (cargados < esperado && fgets(linea, sizeof(linea), fp) != NULL) {
        size_t len = strlen(linea);
        if (len > 0 && linea[len - 1] == '\n') linea[len - 1] = '\0';
        if (strlen(linea) == 0) continue;

        char *campos[7] = {0};
        int idx_campo = 0;
        char *cursor = linea;

        while (idx_campo < 7) {
            campos[idx_campo++] = cursor;
            char *sep = strchr(cursor, '|');
            if (sep == NULL) break;
            *sep = '\0';
            cursor = sep + 1;
        }

        if (idx_campo == 7) {
            Producto p;
            int cant, min_s, d, m, a;
            if (sscanf(campos[2], "%d", &cant) == 1 &&
                sscanf(campos[3], "%d", &min_s) == 1 &&
                sscanf(campos[4], "%d", &d) == 1 &&
                sscanf(campos[5], "%d", &m) == 1 &&
                sscanf(campos[6], "%d", &a) == 1 &&
                strlen(campos[0]) > 0 && strlen(campos[0]) < sizeof(p.codigo) &&
                strlen(campos[1]) > 0 && strlen(campos[1]) < sizeof(p.nombre) &&
                cant >= 0 && min_s >= 0 && esFechaValida(d, m, a)) {
                strcpy(p.codigo, campos[0]);
                strcpy(p.nombre, campos[1]);
                p.cantidad = cant;
                p.stock_minimo = min_s;
                p.dia_cad = d;
                p.mes_cad = m;
                p.anio_cad = a;
                inventario[cargados++] = p;
            }
        }
    }

    fclose(fp);
    total_productos = cargados;
    if (!silencioso) {
        printf("\n[OK] Inventario cargado desde '%s' (%d producto(s)).\n", nombre_archivo, total_productos);
    }
    return 1;
}

void mostrarResumenEstado() {
    int alertas_cad = 0;
    int alertas_stock = 0;

    for (int i = 0; i < total_productos; i++) {
        int dias = diasHastaCaducidad(inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad);
        if (dias <= DIAS_ALERTA_CADUCIDAD) alertas_cad++;
        if (inventario[i].cantidad < inventario[i].stock_minimo) alertas_stock++;
    }

    printf("Productos: %d/%d | Caducidad: %d alerta(s) | Stock bajo: %d | Guardado: %s\n",
           total_productos, MAX_PRODUCTOS, alertas_cad, alertas_stock, ARCHIVO_GUARDADO);
}

void mostrarFichaProducto(const Producto *p) {
    int dias = diasHastaCaducidad(p->dia_cad, p->mes_cad, p->anio_cad);
    printf("\n+--------------------------------------------------+\n");
    printf("| Codigo:        %-33s|\n", p->codigo);
    printf("| Nombre:        %-33s|\n", p->nombre);
    printf("| Cantidad:      %-5d (Minimo: %-18d)|\n", p->cantidad, p->stock_minimo);
    printf("| Caducidad:     %02d/%02d/%04d %-22s|\n", p->dia_cad, p->mes_cad, p->anio_cad, "");
    if (dias < 0) {
        printf("| Estado fecha:  VENCIDO hace %-21d|\n", -dias);
    } else if (dias <= DIAS_ALERTA_CADUCIDAD) {
        printf("| Estado fecha:  PROXIMO a vencer (en %-2d dias)     |\n", dias);
    } else {
        printf("| Estado fecha:  Vigente (%-3d dias restantes)     |\n", dias);
    }
    if (p->cantidad < p->stock_minimo) {
        printf("| Estado stock:  BAJO - Requiere reposicion        |\n");
    } else {
        printf("| Estado stock:  OK                                |\n");
    }
    printf("+--------------------------------------------------+\n");
}

/* REQ002: Registro de nuevos productos */
void registrarProducto() {
    limpiarPantalla();
    if (total_productos >= MAX_PRODUCTOS) {
        printf("\n[ERROR] El inventario llego al limite de %d productos.\n", MAX_PRODUCTOS);
        return;
    }

    do {
        limpiarPantalla();
        printf("\n=== 1. REGISTRO DE NUEVO PRODUCTO ===\n");
        Producto nuevo;
        while (1) {
            leerCadena("Codigo del producto (ej. PROD01): ", nuevo.codigo, sizeof(nuevo.codigo));
            if (buscarIndicePorCodigo(nuevo.codigo) != -1) {
                printf("[!] El codigo '%s' ya existe. Ingrese otro.\n", nuevo.codigo);
            } else {
                break;
            }
        }

        leerCadena("Nombre del producto: ", nuevo.nombre, sizeof(nuevo.nombre));
        nuevo.cantidad = leerEnteroEnRango("Cantidad inicial disponible: ", 0, 1000000);
        nuevo.stock_minimo = leerEnteroEnRango("Stock minimo para alerta: ", 0, 1000000);
        leerFechaValida("Fecha de caducidad (DD/MM/AAAA o DD MM AAAA): ",
                        &nuevo.dia_cad, &nuevo.mes_cad, &nuevo.anio_cad);

        mostrarFichaProducto(&nuevo);
        if (leerConfirmacion("Desea agregar este producto al inventario?")) {
            inventario[total_productos++] = nuevo;
            guardarEnArchivo(ARCHIVO_GUARDADO, 1);
            printf("[OK] Producto '%s' agregado y guardado en %s.\n", nuevo.nombre, ARCHIVO_GUARDADO);
        } else {
            printf("[INFO] Registro descartado.\n");
        }

        if (total_productos >= MAX_PRODUCTOS) {
            printf("[INFO] Se alcanzo el maximo de productos.\n");
            break;
        }
    } while (leerConfirmacion("Desea registrar otro producto?"));
}

/* REQ003: Consulta de productos */
void consultarProductos() {
    limpiarPantalla();
    if (total_productos == 0) {
        printf("\n[INFO] No hay productos registrados todavia.\n");
        return;
    }

    while (1) {
        limpiarPantalla();
        printf("\n=== 2. CONSULTA DE PRODUCTOS ===\n");
        printf("1. Ver listado completo\n");
        printf("2. Buscar por codigo\n");
        printf("3. Buscar por nombre\n");
        printf("0. Volver al menu principal\n");

        int op = leerEnteroEnRango("Elija una opcion: ", 0, 3);
        if (op == 0) return;

        limpiarPantalla();
        if (op == 1) {
            printf("\n=== LISTADO COMPLETO DE PRODUCTOS ===\n");
            printf("\n%-10s | %-22s | %-6s | %-6s | %-10s | %-12s\n",
                   "CODIGO", "NOMBRE", "CANT.", "MIN.", "CADUCIDAD", "ESTADO");
            printf("--------------------------------------------------------------------------------\n");
            for (int i = 0; i < total_productos; i++) {
                int dias = diasHastaCaducidad(inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad);
                const char *estado = "OK";
                if (dias < 0) estado = "VENCIDO";
                else if (dias <= DIAS_ALERTA_CADUCIDAD) estado = "POR VENCER";
                else if (inventario[i].cantidad < inventario[i].stock_minimo) estado = "STOCK BAJO";

                printf("%-10s | %-22s | %-6d | %-6d | %02d/%02d/%04d | %-12s\n",
                       inventario[i].codigo, inventario[i].nombre,
                       inventario[i].cantidad, inventario[i].stock_minimo,
                       inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad,
                       estado);
            }
            pausarAntesDeLimpiar();
        } else if (op == 2) {
            printf("\n=== BUSCAR PRODUCTO POR CODIGO ===\n");
            char codigo[20];
            leerCadena("Ingrese el codigo a buscar: ", codigo, sizeof(codigo));
            int idx = buscarIndicePorCodigo(codigo);
            if (idx == -1) {
                printf("[!] No se encontro ningun producto con el codigo '%s'.\n", codigo);
            } else {
                mostrarFichaProducto(&inventario[idx]);
            }
            pausarAntesDeLimpiar();
        } else if (op == 3) {
            printf("\n=== BUSCAR PRODUCTO POR NOMBRE ===\n");
            char consulta[50], consulta_up[50], nombre_up[50];
            leerCadena("Ingrese parte del nombre a buscar: ", consulta, sizeof(consulta));
            aMayusculas(consulta, consulta_up, sizeof(consulta_up));

            int encontrados = 0;
            for (int i = 0; i < total_productos; i++) {
                aMayusculas(inventario[i].nombre, nombre_up, sizeof(nombre_up));
                if (strstr(nombre_up, consulta_up) != NULL) {
                    mostrarFichaProducto(&inventario[i]);
                    encontrados++;
                }
            }
            if (encontrados == 0) {
                printf("[!] No hubo coincidencias con '%s'.\n", consulta);
            }
            pausarAntesDeLimpiar();
        }
    }
}

/* REQ004: Actualizacion de inventario (entradas, salidas y fecha de caducidad) */
void actualizarInventario() {
    limpiarPantalla();
    if (total_productos == 0) {
        printf("\n[INFO] No hay productos para actualizar.\n");
        return;
    }

    do {
        limpiarPantalla();
        printf("\n=== 3. ACTUALIZAR INVENTARIO ===\n");
        char codigo[20];
        leerCadena("Codigo del producto a actualizar: ", codigo, sizeof(codigo));
        int idx = buscarIndicePorCodigo(codigo);

        if (idx == -1) {
            printf("[!] Producto no encontrado.\n");
        } else {
            while (1) {
                limpiarPantalla();
                printf("\n=== ACTUALIZANDO PRODUCTO ===\n");
                mostrarFichaProducto(&inventario[idx]);
                printf("1. Entrada (+ unidades)\n");
                printf("2. Salida  (- unidades)\n");
                printf("3. Cambiar fecha de caducidad\n");
                printf("0. Volver a buscar otro producto\n");

                int mov = leerEnteroEnRango("Seleccione que desea actualizar (0-3): ", 0, 3);
                if (mov == 0) break;

                limpiarPantalla();
                if (mov == 1) {
                    printf("\n=== ENTRADA DE UNIDADES ===\n");
                    int cant = leerEnteroEnRango("Unidades que ingresan: ", 1, 1000000);
                    inventario[idx].cantidad += cant;
                    guardarEnArchivo(ARCHIVO_GUARDADO, 1);
                    printf("[OK] Entrada guardada. Nueva cantidad de '%s': %d\n",
                           inventario[idx].nombre, inventario[idx].cantidad);
                    pausarAntesDeLimpiar();
                } else if (mov == 2) {
                    printf("\n=== SALIDA DE UNIDADES ===\n");
                    if (inventario[idx].cantidad == 0) {
                        printf("[!] El producto ya tiene 0 unidades disponibles.\n");
                    } else {
                        int cant = leerEnteroEnRango("Unidades que salen: ", 1, inventario[idx].cantidad);
                        inventario[idx].cantidad -= cant;
                        guardarEnArchivo(ARCHIVO_GUARDADO, 1);
                        printf("[OK] Salida guardada. Nueva cantidad de '%s': %d\n",
                               inventario[idx].nombre, inventario[idx].cantidad);
                    }
                    pausarAntesDeLimpiar();
                } else if (mov == 3) {
                    printf("\n=== CAMBIAR FECHA DE CADUCIDAD ===\n");
                    int nuevo_d, nuevo_m, nuevo_a;
                    leerFechaValida("Nueva fecha de caducidad (DD/MM/AAAA o DD MM AAAA): ",
                                    &nuevo_d, &nuevo_m, &nuevo_a);
                    inventario[idx].dia_cad = nuevo_d;
                    inventario[idx].mes_cad = nuevo_m;
                    inventario[idx].anio_cad = nuevo_a;
                    guardarEnArchivo(ARCHIVO_GUARDADO, 1);
                    printf("[OK] Fecha de caducidad de '%s' actualizada a %02d/%02d/%04d y guardada.\n",
                           inventario[idx].nombre, nuevo_d, nuevo_m, nuevo_a);
                    pausarAntesDeLimpiar();
                }
            }
        }
    } while (leerConfirmacion("Desea actualizar otro producto?"));
}

/* REQ005: Control de caducidad */
void revisarCaducidad() {
    limpiarPantalla();
    if (total_productos == 0) {
        printf("\n[INFO] No hay productos registrados.\n");
        return;
    }

    while (1) {
        limpiarPantalla();
        printf("\n=== 4. CONTROL DE CADUCIDAD ===\n");
        printf("1. Consultar por umbral de dias\n");
        printf("0. Volver al menu principal\n");

        int op = leerEnteroEnRango("Elija una opcion: ", 0, 1);
        if (op == 0) return;

        limpiarPantalla();
        int umbral = leerEnteroEnRango("\nMostrar productos que vencen en cuantos dias o menos? (ej. 7): ", 0, 365);
        printf("\n=== RESULTADO DE CADUCIDAD (Umbral: %d dias) ===\n", umbral);
        int alertas = 0;

        for (int i = 0; i < total_productos; i++) {
            int dias = diasHastaCaducidad(inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad);
            if (dias < 0) {
                printf("[VENCIDO] %s (%s) -> Caduco el %02d/%02d/%04d (hace %d dias)\n",
                       inventario[i].nombre, inventario[i].codigo,
                       inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad, -dias);
                alertas++;
            } else if (dias <= umbral) {
                printf("[POR VENCER] %s (%s) -> Vence el %02d/%02d/%04d (en %d dia(s))\n",
                       inventario[i].nombre, inventario[i].codigo,
                       inventario[i].dia_cad, inventario[i].mes_cad, inventario[i].anio_cad, dias);
                alertas++;
            }
        }

        if (alertas == 0) {
            printf("[OK] No hay productos vencidos ni dentro del umbral de %d dias.\n", umbral);
        }
        pausarAntesDeLimpiar();
    }
}

/* REQ006: Control de existencias bajas */
void revisarExistenciasBajas() {
    limpiarPantalla();
    if (total_productos == 0) {
        printf("\n[INFO] No hay productos registrados.\n");
        return;
    }

    while (1) {
        limpiarPantalla();
        printf("\n=== 5. CONTROL DE EXISTENCIAS BAJAS ===\n");
        int alertas = 0;

        for (int i = 0; i < total_productos; i++) {
            if (inventario[i].cantidad < inventario[i].stock_minimo) {
                int faltan = inventario[i].stock_minimo - inventario[i].cantidad;
                printf("[REPOSICION] %s (%s) -> Actual: %d | Minimo: %d | Faltan al menos: %d\n",
                       inventario[i].nombre, inventario[i].codigo,
                       inventario[i].cantidad, inventario[i].stock_minimo, faltan);
                alertas++;
            }
        }

        if (alertas == 0) {
            printf("[OK] Todos los productos estan por encima o en su stock minimo.\n");
        }

        printf("\n1. Actualizar vista\n");
        printf("0. Volver al menu principal\n");
        int op = leerEnteroEnRango("Elija una opcion: ", 0, 1);
        if (op == 0) return;
    }
}

/* CRUD - Eliminar producto */
void eliminarProducto(void) {
    limpiarPantalla();
    if (total_productos == 0) {
        printf("\n[INFO] No hay productos registrados para eliminar.\n");
        return;
    }

    do {
        limpiarPantalla();
        printf("\n=== 6. ELIMINAR PRODUCTO ===\n");
        char codigo[20];
        leerCadena("Codigo del producto a eliminar: ", codigo, sizeof(codigo));

        int idx = buscarIndicePorCodigo(codigo);
        if (idx == -1) {
            printf("[!] No se encontro ningun producto con el codigo '%s'.\n", codigo);
        } else {
            mostrarFichaProducto(&inventario[idx]);
            if (leerConfirmacion("Seguro que desea eliminar este producto?")) {
                for (int i = idx; i < total_productos - 1; i++) {
                    inventario[i] = inventario[i + 1];
                }
                total_productos--;
                guardarEnArchivo(ARCHIVO_GUARDADO, 1);
                printf("[OK] Producto eliminado y cambios guardados en %s.\n", ARCHIVO_GUARDADO);
            } else {
                printf("[INFO] Eliminacion cancelada.\n");
            }
        }

        if (total_productos == 0) {
            printf("[INFO] Ya no quedan productos en el inventario.\n");
            break;
        }
    } while (leerConfirmacion("Desea eliminar otro producto?"));
}

/* REQ001 & REQ007: Menu principal, auto-guardado, limpieza y salida ordenada */
int main() {
    crearCarpetaInventario();
    limpiarPantalla();
    printf("============================================================\n");
    printf("       SISTEMA INTERACTIVO DE CONTROL DE INVENTARIO        \n");
    printf("============================================================\n");
    cargarDesdeArchivo(ARCHIVO_GUARDADO, 0);
    pausarAntesDeLimpiar();

    while (1) {
        limpiarPantalla();
        printf("\n------------------------------------------------------------\n");
        mostrarResumenEstado();
        printf("------------------------------------------------------------\n");
        printf("1. Registrar nuevo producto\n");
        printf("2. Consultar productos (listado / codigo / nombre)\n");
        printf("3. Actualizar inventario (stock / fecha caducidad)\n");
        printf("4. Revisar fechas de caducidad\n");
        printf("5. Revisar existencias bajas\n");
        printf("6. Eliminar producto\n");
        printf("7. Salir del sistema\n");

        int opcion = leerEnteroEnRango("Seleccione una opcion (1-7): ", 1, 7);

        switch (opcion) {
            case 1:
                registrarProducto();
                pausarAntesDeLimpiar();
                break;
            case 2:
                consultarProductos();
                break;
            case 3:
                actualizarInventario();
                pausarAntesDeLimpiar();
                break;
            case 4:
                revisarCaducidad();
                break;
            case 5:
                revisarExistenciasBajas();
                break;
            case 6:
                eliminarProducto();
                pausarAntesDeLimpiar();
                break;
            case 7:
                guardarEnArchivo(ARCHIVO_GUARDADO, 1);
                if (leerConfirmacion("Seguro que desea salir del programa?")) {
                    limpiarPantalla();
                    printf("\nGracias por usar el sistema. Hasta pronto!\n");
                    return 0;
                }
                limpiarPantalla();
                break;
        }
    }
}
