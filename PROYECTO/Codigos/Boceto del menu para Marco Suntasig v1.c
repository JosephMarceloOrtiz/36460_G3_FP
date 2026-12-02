#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PRODUCTOS 100
#define MAX_NOMBRE 60
#define MAX_CODIGO 20

typedef struct {
    int dia;
    int mes;
    int anio;
} Fecha;

typedef struct {
    char codigo[MAX_CODIGO];
    char nombre[MAX_NOMBRE];
    int cantidad;
    int stockMinimo;
    Fecha caducidad;
    int activo;
} Producto;

/* Prototipos de funciones */
void limpiarBuffer(void);
int leerEntero(const char *mensaje);
void leerTexto(const char *mensaje, char *destino, int tamano);
void mostrarMenu(void);
int buscarIndicePorCodigo(const Producto inventario[], int total, const char *codigo);
void registrarProducto(Producto inventario[], int *total);
void consultarProductos(const Producto inventario[], int total);
void actualizarCantidad(Producto inventario[], int total);
void mostrarAlertas(const Producto inventario[], int total);
int fechaProximaAVencer(Fecha f, Fecha hoy);

int main(void) {
    Producto inventario[MAX_PRODUCTOS];
    int totalProductos = 0;
    int opcion;

    do {
        mostrarMenu();
        opcion = leerEntero("Seleccione una opcion: ");

        switch (opcion) {
            case 1:
                registrarProducto(inventario, &totalProductos);
                break;
            case 2:
                consultarProductos(inventario, totalProductos);
                break;
            case 3:
                actualizarCantidad(inventario, totalProductos);
                break;
            case 4:
                mostrarAlertas(inventario, totalProductos);
                break;
            case 0:
                printf("\nSaliendo del programa... Hasta pronto.\n");
                break;
            default:
                printf("\n[!] Opcion no valida. Intente nuevamente.\n");
                break;
        }

        if (opcion != 0) {
            printf("\nPresione ENTER para continuar...");
            limpiarBuffer();
        }

    } while (opcion != 0);

    return 0;
}

/* Limpia caracteres residuales en el buffer de entrada (stdin) */
void limpiarBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* descartar */
    }
}

/* Lee un entero de forma segura evitando bucles infinitos por letras */
int leerEntero(const char *mensaje) {
    int valor;
    int resultado;

    while (1) {
        printf("%s", mensaje);
        resultado = scanf("%d", &valor);
        if (resultado == 1) {
            limpiarBuffer();
            return valor;
        } else {
            printf("[!] Entrada invalida. Ingrese un numero entero.\n");
            limpiarBuffer();
        }
    }
}

/* Lee cadenas de texto permitiendo espacios */
void leerTexto(const char *mensaje, char *destino, int tamano) {
    printf("%s", mensaje);
    if (fgets(destino, tamano, stdin) != NULL) {
        size_t len = strlen(destino);
        if (len > 0 && destino[len - 1] == '\n') {
            destino[len - 1] = '\0';
        } else {
            limpiarBuffer();
        }
    }
}

void mostrarMenu(void) {
    printf("\n==============================================\n");
    printf("   CONTROL DE VIVERES    \n");
    printf("==============================================\n");
    printf("1. Registrar producto\n");
    printf("2. Consultar productos registrados\n");
    printf("3. Actualizar cantidad (ingreso / salida)\n");
    printf("4. Mostrar alertas (stock bajo / caducidad)\n");
    printf("0. Salir\n");
    printf("==============================================\n");
}

int buscarIndicePorCodigo(const Producto inventario[], int total, const char *codigo) {
    int i;
    for (i = 0; i < total; i++) {
        if (inventario[i].activo && strcmp(inventario[i].codigo, codigo) == 0) {
            return i;
        }
    }
    return -1;
}

void registrarProducto(Producto inventario[], int *total) {
    if (*total >= MAX_PRODUCTOS) {
        printf("\n[!] Capacidad maxima alcanzada (%d productos).\n", MAX_PRODUCTOS);
        return;
    }

    Producto nuevo;
    printf("\n--- Registrar Producto ---\n");
    leerTexto("Codigo: ", nuevo.codigo, MAX_CODIGO);

    if (strlen(nuevo.codigo) == 0) {
        printf("[!] El codigo no puede estar vacio.\n");
        return;
    }

    if (buscarIndicePorCodigo(inventario, *total, nuevo.codigo) != -1) {
        printf("[!] Ya existe un producto con ese codigo.\n");
        return;
    }

    leerTexto("Nombre del producto: ", nuevo.nombre, MAX_NOMBRE);

    do {
        nuevo.cantidad = leerEntero("Cantidad disponible: ");
        if (nuevo.cantidad < 0) {
            printf("[!] La cantidad no puede ser negativa.\n");
        }
    } while (nuevo.cantidad < 0);

    do {
        nuevo.stockMinimo = leerEntero("Nivel minimo de stock (alerta): ");
        if (nuevo.stockMinimo < 0) {
            printf("[!] El stock minimo no puede ser negativo.\n");
        }
    } while (nuevo.stockMinimo < 0);

    printf("Fecha de caducidad:\n");
    nuevo.caducidad.dia = leerEntero("  Dia (1-31): ");
    nuevo.caducidad.mes = leerEntero("  Mes (1-12): ");
    nuevo.caducidad.anio = leerEntero("  Anio (ej. 2026): ");
    nuevo.activo = 1;

    inventario[*total] = nuevo;
    (*total)++;

    printf("\n[OK] Producto registrado correctamente en memoria.\n");
}

void consultarProductos(const Producto inventario[], int total) {
    int i;
    int encontrados = 0;

    printf("\n--- Productos Registrados ---\n");
    for (i = 0; i < total; i++) {
        if (inventario[i].activo) {
            printf("[%d] Codigo: %s | Nombre: %s | Stock: %d (Min: %d) | Caduca: %02d/%02d/%04d\n",
                   encontrados + 1,
                   inventario[i].codigo,
                   inventario[i].nombre,
                   inventario[i].cantidad,
                   inventario[i].stockMinimo,
                   inventario[i].caducidad.dia,
                   inventario[i].caducidad.mes,
                   inventario[i].caducidad.anio);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("No hay productos registrados todavia.\n");
    }
}

void actualizarCantidad(Producto inventario[], int total) {
    char codigoBuscado[MAX_CODIGO];
    int indice;
    int tipoMovimiento;
    int delta;

    if (total == 0) {
        printf("\n[!] No hay productos registrados para actualizar.\n");
        return;
    }

    printf("\n--- Actualizar Cantidad ---\n");
    leerTexto("Ingrese el codigo del producto: ", codigoBuscado, MAX_CODIGO);
    indice = buscarIndicePorCodigo(inventario, total, codigoBuscado);

    if (indice == -1) {
        printf("[!] Producto no encontrado.\n");
        return;
    }

    printf("Producto: %s | Stock actual: %d\n",
           inventario[indice].nombre, inventario[indice].cantidad);
    printf("1. Ingreso de mercancia (+)\n");
    printf("2. Salida de mercancia (-)\n");

    tipoMovimiento = leerEntero("Elija movimiento (1 o 2): ");
    if (tipoMovimiento != 1 && tipoMovimiento != 2) {
        printf("[!] Movimiento no valido.\n");
        return;
    }

    delta = leerEntero("Cantidad a mover: ");
    if (delta <= 0) {
        printf("[!] La cantidad debe ser mayor que cero.\n");
        return;
    }

    if (tipoMovimiento == 1) {
        inventario[indice].cantidad += delta;
        printf("[OK] Ingreso aplicado. Nuevo stock: %d\n", inventario[indice].cantidad);
    } else {
        if (delta > inventario[indice].cantidad) {
            printf("[!] No hay suficiente stock disponible (actual: %d).\n",
                   inventario[indice].cantidad);
        } else {
            inventario[indice].cantidad -= delta;
            printf("[OK] Salida aplicada. Nuevo stock: %d\n", inventario[indice].cantidad);
        }
    }
}

/* Conversion simple a dias para comparar proximidad de caducidad en pruebas */
static long fechaADias(Fecha f) {
    return (long)f.anio * 365L + (long)f.mes * 30L + (long)f.dia;
}

/* Retorna 1 si esta vencida o dentro de los proximos 7 dias respecto a 'hoy' */
int fechaProximaAVencer(Fecha f, Fecha hoy) {
    long diff = fechaADias(f) - fechaADias(hoy);
    return (diff <= 7);
}

void mostrarAlertas(const Producto inventario[], int total) {
    Fecha hoy;
    int i;
    int hayAlertas = 0;

    if (total == 0) {
        printf("\n[!] No hay productos registrados para evaluar alertas.\n");
        return;
    }

    printf("\n--- Alertas de Stock Bajo y Caducidad ---\n");
    printf("Ingrese la fecha de referencia (hoy) para probar caducidad:\n");
    hoy.dia = leerEntero("  Dia: ");
    hoy.mes = leerEntero("  Mes: ");
    hoy.anio = leerEntero("  Anio: ");

    printf("\nResultados:\n");
    for (i = 0; i < total; i++) {
        if (!inventario[i].activo) {
            continue;
        }

        int stockBajo = (inventario[i].cantidad <= inventario[i].stockMinimo);
        int porVencer = fechaProximaAVencer(inventario[i].caducidad, hoy);

        if (stockBajo || porVencer) {
            hayAlertas = 1;
            printf("- %s (%s) | Stock: %d/%d | Caduca: %02d/%02d/%04d -> ",
                   inventario[i].nombre,
                   inventario[i].codigo,
                   inventario[i].cantidad,
                   inventario[i].stockMinimo,
                   inventario[i].caducidad.dia,
                   inventario[i].caducidad.mes,
                   inventario[i].caducidad.anio);

            if (stockBajo && porVencer) {
                printf("ALERTA: STOCK BAJO y PROXIMA CADUCIDAD / VENCIDO\n");
            } else if (stockBajo) {
                printf("ALERTA: STOCK BAJO\n");
            } else {
                printf("ALERTA: PROXIMA CADUCIDAD / VENCIDO\n");
            }
        }
    }

    if (!hayAlertas) {
        printf("Todo en orden: no hay productos con stock bajo ni proximos a caducar.\n");
    }
}
