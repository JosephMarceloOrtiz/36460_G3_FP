#include <stdio.h>              // Entrada/salida estándar (printf, scanf, fgets, fopen, fprintf, fclose).
#include <stdlib.h>             // Utilidades estándar del sistema (system).
#include <string.h>             // Funciones de cadenas (strlen, strcmp, strcpy, strcspn, strchr, strstr).
#include <ctype.h>              // Clasificación y conversión de caracteres (isdigit, toupper, isspace).
#include <time.h>               // Manejo de fecha y hora del sistema para calcular caducidad.

#ifdef _WIN32
#include <direct.h>             // Creación de directorios en Windows (_mkdir).
#define CREAR_CARPETA(dir) _mkdir(dir)
#else
#include <sys/stat.h>           // Creación de directorios en sistemas tipo Unix/Linux/macOS (mkdir).
#define CREAR_CARPETA(dir) mkdir(dir, 0777)
#endif

#define MAX_PRODUCTOS 100       // Capacidad máxima del arreglo de productos.
#define DIAS_ALERTA_CADUCIDAD 7 // Umbral por defecto para alertar productos próximos a vencer.
#define CARPETA "INVENTARIO_CRUD" // Carpeta contenedora del archivo de datos.
#define ARCHIVO "INVENTARIO_CRUD/INVENTARIO.txt" // Ruta centralizada del archivo delimitado por '|'.

typedef struct                  // Define un tipo de dato compuesto para agrupar los datos de un producto.
{
    char codigo[10];            // Código de producto (ej. P0001: 'P' + 4 dígitos).
    char nombre[50];            // Nombre descriptivo del producto.
    int cantidad;               // Unidades disponibles en inventario.
    int stockMinimo;            // Cantidad mínima requerida antes de alertar reposición.
    int diaCad;                 // Día de caducidad (1-31).
    int mesCad;                 // Mes de caducidad (1-12).
    int anioCad;                // Año de caducidad.
    char estadoCaducidad[20];   // Estado calculado: "VENCIDO", "POR VENCER" o "VIGENTE".
    char estadoStock[20];       // Estado calculado: "STOCK BAJO" o "STOCK OK".
} Producto;

Producto inventario[MAX_PRODUCTOS]; // Arreglo en memoria de productos registrados.
int totalProductos = 0;         // Cantidad actual de productos cargados.

// Prototipos de funciones (siguiendo la organización modular del código de referencia)
void crearCarpeta(void);
void limpiarBuffer(void);
void limpiarPantalla(void);
void pausarAntesDeLimpiar(void);
int validarCodigo(char codigo[]);
int esFechaValida(int d, int m, int a);
void leerFechaValida(const char *mensaje, int *dia, int *mes, int *anio);
int leerEnteroEnRango(const char *mensaje, int minVal, int maxVal);
int leerConfirmacion(const char *mensaje);
void aMayusculas(const char *src, char *dst, size_t tam);
int buscarIndicePorCodigo(const char *codigo);
int diasHastaCaducidad(int d, int m, int a);
void calcularEstadoCaducidad(Producto *p, int *diasRestantes);
void calcularEstadoStock(Producto *p);
void recalcularEstadosTodos(void);
void mostrarResumenEstado(void);
void mostrarFichaProducto(const Producto *p);
int guardarEnArchivo(const char *rutaArchivo, int silencioso);
int cargarDesdeArchivo(const char *rutaArchivo, int silencioso);
void registrarProducto(void);
void consultarProductos(void);
void actualizarInventario(void);
void revisarCaducidad(void);
void revisarExistenciasBajas(void);

int main(void)
{
    int opcion;

    crearCarpeta();             // Crea la carpeta destino antes de leer o escribir registros.
    limpiarPantalla();
    printf("============================================================\n");
    printf("       SISTEMA INTERACTIVO DE CONTROL DE INVENTARIO        \n");
    printf("============================================================\n");
    cargarDesdeArchivo(ARCHIVO, 0);

    do
    {
        recalcularEstadosTodos();
        printf("\n------------------------------------------------------------\n");
        mostrarResumenEstado();
        printf("------------------------------------------------------------\n");
        printf("1. Registrar nuevo producto\n");
        printf("2. Consultar productos (listado / codigo / nombre)\n");
        printf("3. Actualizar inventario (stock / fecha caducidad)\n");
        printf("4. Revisar fechas de caducidad\n");
        printf("5. Revisar existencias bajas\n");
        printf("6. Salir del sistema\n");

        opcion = leerEnteroEnRango("Seleccione una opcion (1-6): ", 1, 6);

        switch (opcion)
        {
            case 1:
                registrarProducto();
                pausarAntesDeLimpiar();
                break;
            case 2:
                consultarProductos();
                pausarAntesDeLimpiar();
                break;
            case 3:
                actualizarInventario();
                pausarAntesDeLimpiar();
                break;
            case 4:
                revisarCaducidad();
                pausarAntesDeLimpiar();
                break;
            case 5:
                revisarExistenciasBajas();
                pausarAntesDeLimpiar();
                break;
            case 6:
                guardarEnArchivo(ARCHIVO, 1);
                if (leerConfirmacion("Seguro que desea salir del programa?"))
                {
                    limpiarPantalla();
                    printf("\nFin del programa.\n");
                    return 0;
                }
                limpiarPantalla();
                break;
        }
    } while (1);
}

void crearCarpeta(void)
{
    CREAR_CARPETA(CARPETA);     // Crea la carpeta si aún no existe.
}

void limpiarBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}

void limpiarPantalla(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausarAntesDeLimpiar(void)
{
    printf("\nPresione ENTER para continuar...");
    limpiarBuffer();
    limpiarPantalla();
}

/* Valida formato de código tipo P0001 ('P' o 'p' + 4 dígitos numéricos) */
int validarCodigo(char codigo[])
{
    int i;
    if (strlen(codigo) != 5)
        return 0;
    if (codigo[0] != 'P' && codigo[0] != 'p')
        return 0;
    for (i = 1; i < 5; i++)
    {
        if (!isdigit((unsigned char)codigo[i]))
            return 0;
    }
    codigo[0] = 'P';            // Normaliza a mayúscula 'P', igual que 'L' en validarID.
    return 1;
}

void aMayusculas(const char *src, char *dst, size_t tam)
{
    size_t i = 0;
    while (src[i] && i + 1 < tam)
    {
        dst[i] = (char)toupper((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

int buscarIndicePorCodigo(const char *codigo)
{
    char codBuscado[10], codItem[10];
    aMayusculas(codigo, codBuscado, sizeof(codBuscado));
    for (int i = 0; i < totalProductos; i++)
    {
        aMayusculas(inventario[i].codigo, codItem, sizeof(codItem));
        if (strcmp(codItem, codBuscado) == 0)
            return i;
    }
    return -1;
}

int leerEnteroEnRango(const char *mensaje, int minVal, int maxVal)
{
    char linea[64];
    int valor;
    char extra;

    while (1)
    {
        printf("%s", mensaje);
        if (fgets(linea, sizeof(linea), stdin) != NULL)
        {
            if (sscanf(linea, " %d %c", &valor, &extra) == 1)
            {
                if (valor >= minVal && valor <= maxVal)
                    return valor;
                printf("ERROR: El valor debe estar entre %d y %d.\n", minVal, maxVal);
            }
            else
            {
                printf("ERROR: Ingrese un numero entero valido.\n");
            }
        }
    }
}

int leerConfirmacion(const char *mensaje)
{
    char respuesta;
    while (1)
    {
        printf("%s (S/N): ", mensaje);
        if (scanf(" %c", &respuesta) == 1)
        {
            limpiarBuffer();
            if (respuesta == 'S' || respuesta == 's')
                return 1;
            if (respuesta == 'N' || respuesta == 'n')
                return 0;
        }
        else
        {
            limpiarBuffer();
        }
        printf("ERROR: Responda con S o N.\n");
    }
}

int esFechaValida(int d, int m, int a)
{
    if (a < 2000 || a > 2100 || m < 1 || m > 12 || d < 1)
        return 0;
    int diasMes[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((a % 4 == 0 && a % 100 != 0) || (a % 400 == 0))
        diasMes[2] = 29;
    return d <= diasMes[m];
}

void leerFechaValida(const char *mensaje, int *dia, int *mes, int *anio)
{
    char fechaStr[32];
    int d, m, a;

    while (1)
    {
        printf("%s", mensaje);
        if (fgets(fechaStr, sizeof(fechaStr), stdin) != NULL)
        {
            fechaStr[strcspn(fechaStr, "\n")] = '\0';
            if ((sscanf(fechaStr, "%d/%d/%d", &d, &m, &a) == 3 ||
                 sscanf(fechaStr, "%d-%d-%d", &d, &m, &a) == 3 ||
                 sscanf(fechaStr, "%d %d %d", &d, &m, &a) == 3) &&
                esFechaValida(d, m, a))
            {
                *dia = d;
                *mes = m;
                *anio = a;
                return;
            }
        }
        printf("ERROR: Fecha invalida. Use formato DD/MM/AAAA (ej. 25/12/2026).\n");
    }
}

int diasHastaCaducidad(int d, int m, int a)
{
    time_t ahora = time(NULL);
    struct tm *tmActual = localtime(&ahora);

    struct tm hoy = {0};
    hoy.tm_year = tmActual->tm_year;
    hoy.tm_mon = tmActual->tm_mon;
    hoy.tm_mday = tmActual->tm_mday;

    struct tm cad = {0};
    cad.tm_year = a - 1900;
    cad.tm_mon = m - 1;
    cad.tm_mday = d;

    time_t tHoy = mktime(&hoy);
    time_t tCad = mktime(&cad);

    return (int)(difftime(tCad, tHoy) / (60 * 60 * 24));
}

void calcularEstadoCaducidad(Producto *p, int *diasRestantes)
{
    int dias = diasHastaCaducidad(p->diaCad, p->mesCad, p->anioCad);
    if (diasRestantes != NULL)
        *diasRestantes = dias;

    if (dias < 0)
        strcpy(p->estadoCaducidad, "VENCIDO");
    else if (dias <= DIAS_ALERTA_CADUCIDAD)
        strcpy(p->estadoCaducidad, "POR VENCER");
    else
        strcpy(p->estadoCaducidad, "VIGENTE");
}

void calcularEstadoStock(Producto *p)
{
    if (p->cantidad < p->stockMinimo)
        strcpy(p->estadoStock, "STOCK BAJO");
    else
        strcpy(p->estadoStock, "STOCK OK");
}

void recalcularEstadosTodos(void)
{
    for (int i = 0; i < totalProductos; i++)
    {
        calcularEstadoCaducidad(&inventario[i], NULL);
        calcularEstadoStock(&inventario[i]);
    }
}

void mostrarResumenEstado(void)
{
    int alertasCad = 0;
    int alertasStock = 0;

    for (int i = 0; i < totalProductos; i++)
    {
        if (strcmp(inventario[i].estadoCaducidad, "VENCIDO") == 0 ||
            strcmp(inventario[i].estadoCaducidad, "POR VENCER") == 0)
            alertasCad++;
        if (strcmp(inventario[i].estadoStock, "STOCK BAJO") == 0)
            alertasStock++;
    }

    printf("Productos: %d/%d | Caducidad: %d alerta(s) | Stock bajo: %d | Archivo: %s\n",
           totalProductos, MAX_PRODUCTOS, alertasCad, alertasStock, ARCHIVO);
}

void mostrarFichaProducto(const Producto *p)
{
    int dias;
    Producto copia = *p;
    calcularEstadoCaducidad(&copia, &dias);
    calcularEstadoStock(&copia);

    printf("\n+--------------------------------------------------+\n");
    printf("| Codigo:        %-33s|\n", copia.codigo);
    printf("| Nombre:        %-33s|\n", copia.nombre);
    printf("| Cantidad:      %-5d (Minimo: %-18d)|\n", copia.cantidad, copia.stockMinimo);
    printf("| Caducidad:     %02d/%02d/%04d %-22s|\n", copia.diaCad, copia.mesCad, copia.anioCad, "");
    if (dias < 0)
        printf("| Estado fecha:  VENCIDO hace %-21d|\n", -dias);
    else if (dias <= DIAS_ALERTA_CADUCIDAD)
        printf("| Estado fecha:  PROXIMO a vencer (en %-2d dias)     |\n", dias);
    else
        printf("| Estado fecha:  Vigente (%-3d dias restantes)     |\n", dias);

    if (strcmp(copia.estadoStock, "STOCK BAJO") == 0)
        printf("| Estado stock:  STOCK BAJO - Requiere reposicion  |\n");
    else
        printf("| Estado stock:  STOCK OK                          |\n");
    printf("+--------------------------------------------------+\n");
}

int guardarEnArchivo(const char *rutaArchivo, int silencioso)
{
    FILE *archivo = fopen(rutaArchivo, "w");
    if (archivo == NULL)
    {
        if (!silencioso)
            printf("ERROR: No se pudo abrir '%s' para guardar.\n", rutaArchivo);
        return 0;
    }

    fprintf(archivo, "TOTAL|%d\n", totalProductos);
    for (int i = 0; i < totalProductos; i++)
    {
        fprintf(archivo, "%s|%s|%d|%d|%d|%d|%d|%s|%s\n",
                inventario[i].codigo,
                inventario[i].nombre,
                inventario[i].cantidad,
                inventario[i].stockMinimo,
                inventario[i].diaCad,
                inventario[i].mesCad,
                inventario[i].anioCad,
                inventario[i].estadoCaducidad,
                inventario[i].estadoStock);
    }

    fclose(archivo);
    if (!silencioso)
        printf("Datos guardados correctamente en '%s'.\n", rutaArchivo);
    return 1;
}

int cargarDesdeArchivo(const char *rutaArchivo, int silencioso)
{
    FILE *archivo = fopen(rutaArchivo, "r");
    if (archivo == NULL)
    {
        if (!silencioso)
            printf("INFO: No se encontro '%s'. Se iniciara un inventario nuevo.\n", rutaArchivo);
        totalProductos = 0;
        return 0;
    }

    char linea[256];
    int esperado = -1;
    int cargados = 0;

    if (fgets(linea, sizeof(linea), archivo) == NULL ||
        sscanf(linea, "TOTAL|%d", &esperado) != 1 ||
        esperado < 0 || esperado > MAX_PRODUCTOS)
    {
        if (!silencioso)
            printf("ERROR: Encabezado invalido en '%s'.\n", rutaArchivo);
        fclose(archivo);
        return 0;
    }

    while (cargados < esperado && fgets(linea, sizeof(linea), archivo) != NULL)
    {
        linea[strcspn(linea, "\n")] = '\0';
        if (strlen(linea) == 0)
            continue;

        char *campos[9] = {0};
        int idxCampo = 0;
        char *cursor = linea;

        while (idxCampo < 9)
        {
            campos[idxCampo++] = cursor;
            char *sep = strchr(cursor, '|');
            if (sep == NULL)
                break;
            *sep = '\0';
            cursor = sep + 1;
        }

        if (idxCampo >= 7)
        {
            Producto p;
            int cant, minS, d, m, a;
            if (sscanf(campos[2], "%d", &cant) == 1 &&
                sscanf(campos[3], "%d", &minS) == 1 &&
                sscanf(campos[4], "%d", &d) == 1 &&
                sscanf(campos[5], "%d", &m) == 1 &&
                sscanf(campos[6], "%d", &a) == 1 &&
                validarCodigo(campos[0]) &&
                strlen(campos[1]) > 0 && strlen(campos[1]) < sizeof(p.nombre) &&
                cant >= 0 && minS >= 0 && esFechaValida(d, m, a))
            {
                strcpy(p.codigo, campos[0]);
                strcpy(p.nombre, campos[1]);
                p.cantidad = cant;
                p.stockMinimo = minS;
                p.diaCad = d;
                p.mesCad = m;
                p.anioCad = a;
                calcularEstadoCaducidad(&p, NULL);
                calcularEstadoStock(&p);
                inventario[cargados++] = p;
            }
        }
    }

    fclose(archivo);
    totalProductos = cargados;
    if (!silencioso)
        printf("Inventario cargado desde '%s' (%d producto(s)).\n", rutaArchivo, totalProductos);
    return 1;
}

void registrarProducto(void)
{
    if (totalProductos >= MAX_PRODUCTOS)
    {
        printf("\nERROR: Se alcanzo el limite de %d productos.\n", MAX_PRODUCTOS);
        return;
    }

    printf("\n========================================\n");
    printf("        REGISTRO DE PRODUCTO\n");
    printf("========================================\n");

    do
    {
        Producto nuevo;

        do
        {
            printf("Ingrese codigo (Ej. P0001): ");
            scanf("%9s", nuevo.codigo);
            limpiarBuffer();
            if (!validarCodigo(nuevo.codigo))
            {
                printf("ERROR: Formato de codigo incorrecto (use 'P' + 4 digitos).\n");
            }
            else if (buscarIndicePorCodigo(nuevo.codigo) != -1)
            {
                printf("ERROR: El codigo '%s' ya esta registrado.\n", nuevo.codigo);
                nuevo.codigo[0] = '\0';
            }
        } while (!validarCodigo(nuevo.codigo));

        do
        {
            printf("Ingrese nombre del producto: ");
            fgets(nuevo.nombre, sizeof(nuevo.nombre), stdin);
            nuevo.nombre[strcspn(nuevo.nombre, "\n")] = '\0';
            for (size_t i = 0; nuevo.nombre[i]; i++)
            {
                if (nuevo.nombre[i] == '|')
                    nuevo.nombre[i] = '/';
            }
            if (strlen(nuevo.nombre) == 0)
                printf("ERROR: El nombre no puede estar vacio.\n");
        } while (strlen(nuevo.nombre) == 0);

        nuevo.cantidad = leerEnteroEnRango("Ingrese cantidad inicial: ", 0, 1000000);
        nuevo.stockMinimo = leerEnteroEnRango("Ingrese stock minimo: ", 0, 1000000);
        leerFechaValida("Ingrese fecha de caducidad (DD/MM/AAAA): ",
                        &nuevo.diaCad, &nuevo.mesCad, &nuevo.anioCad);

        calcularEstadoCaducidad(&nuevo, NULL);
        calcularEstadoStock(&nuevo);
        mostrarFichaProducto(&nuevo);

        if (leerConfirmacion("Desea guardar este producto?"))
        {
            inventario[totalProductos++] = nuevo;
            guardarEnArchivo(ARCHIVO, 1);
            printf("Registro guardado correctamente.\n");
        }
        else
        {
            printf("Registro descartado.\n");
        }

        if (totalProductos >= MAX_PRODUCTOS)
            break;
    } while (leerConfirmacion("Desea registrar otro producto?"));
}

void consultarProductos(void)
{
    if (totalProductos == 0)
    {
        printf("\nNo hay productos registrados.\n");
        return;
    }

    printf("\n=== CONSULTA DE PRODUCTOS ===\n");
    printf("1. Ver listado completo\n");
    printf("2. Buscar por codigo\n");
    printf("3. Buscar por nombre\n");
    printf("0. Volver al menu principal\n");

    int op = leerEnteroEnRango("Elija una opcion: ", 0, 3);
    if (op == 0)
        return;

    if (op == 1)
    {
        printf("\n%-8s | %-22s | %-6s | %-6s | %-10s | %-12s\n",
               "CODIGO", "NOMBRE", "CANT.", "MIN.", "CADUCIDAD", "ESTADO");
        printf("------------------------------------------------------------------------------\n");
        for (int i = 0; i < totalProductos; i++)
        {
            const char *estado = inventario[i].estadoCaducidad;
            if (strcmp(estado, "VIGENTE") == 0 && strcmp(inventario[i].estadoStock, "STOCK BAJO") == 0)
                estado = "STOCK BAJO";

            printf("%-8s | %-22s | %-6d | %-6d | %02d/%02d/%04d | %-12s\n",
                   inventario[i].codigo, inventario[i].nombre,
                   inventario[i].cantidad, inventario[i].stockMinimo,
                   inventario[i].diaCad, inventario[i].mesCad, inventario[i].anioCad,
                   estado);
        }
    }
    else if (op == 2)
    {
        char codigo[10];
        printf("Ingrese codigo a buscar (Ej. P0001): ");
        scanf("%9s", codigo);
        limpiarBuffer();
        int idx = buscarIndicePorCodigo(codigo);
        if (idx == -1)
            printf("No se encontro producto con codigo '%s'.\n", codigo);
        else
            mostrarFichaProducto(&inventario[idx]);
    }
    else if (op == 3)
    {
        char consulta[50], consultaUp[50], nombreUp[50];
        int encontrados = 0;
        printf("Ingrese parte del nombre a buscar: ");
        fgets(consulta, sizeof(consulta), stdin);
        consulta[strcspn(consulta, "\n")] = '\0';
        aMayusculas(consulta, consultaUp, sizeof(consultaUp));

        for (int i = 0; i < totalProductos; i++)
        {
            aMayusculas(inventario[i].nombre, nombreUp, sizeof(nombreUp));
            if (strstr(nombreUp, consultaUp) != NULL)
            {
                mostrarFichaProducto(&inventario[i]);
                encontrados++;
            }
        }
        if (encontrados == 0)
            printf("No hubo coincidencias con '%s'.\n", consulta);
    }
}

void actualizarInventario(void)
{
    if (totalProductos == 0)
    {
        printf("\nNo hay productos para actualizar.\n");
        return;
    }

    printf("\n=== ACTUALIZAR INVENTARIO ===\n");
    do
    {
        char codigo[10];
        printf("Ingrese codigo del producto: ");
        scanf("%9s", codigo);
        limpiarBuffer();

        int idx = buscarIndicePorCodigo(codigo);
        if (idx == -1)
        {
            printf("ERROR: Producto no encontrado.\n");
        }
        else
        {
            mostrarFichaProducto(&inventario[idx]);
            printf("1. Entrada (+ unidades)\n");
            printf("2. Salida  (- unidades)\n");
            printf("3. Cambiar fecha de caducidad\n");
            printf("0. Cancelar\n");

            int mov = leerEnteroEnRango("Seleccione opcion (0-3): ", 0, 3);
            if (mov == 1)
            {
                int cant = leerEnteroEnRango("Unidades que ingresan: ", 1, 1000000);
                inventario[idx].cantidad += cant;
                calcularEstadoStock(&inventario[idx]);
                guardarEnArchivo(ARCHIVO, 1);
                printf("Entrada registrada. Nueva cantidad: %d\n", inventario[idx].cantidad);
            }
            else if (mov == 2)
            {
                if (inventario[idx].cantidad == 0)
                {
                    printf("El producto ya tiene 0 unidades.\n");
                }
                else
                {
                    int cant = leerEnteroEnRango("Unidades que salen: ", 1, inventario[idx].cantidad);
                    inventario[idx].cantidad -= cant;
                    calcularEstadoStock(&inventario[idx]);
                    guardarEnArchivo(ARCHIVO, 1);
                    printf("Salida registrada. Nueva cantidad: %d\n", inventario[idx].cantidad);
                }
            }
            else if (mov == 3)
            {
                leerFechaValida("Nueva fecha de caducidad (DD/MM/AAAA): ",
                                &inventario[idx].diaCad,
                                &inventario[idx].mesCad,
                                &inventario[idx].anioCad);
                calcularEstadoCaducidad(&inventario[idx], NULL);
                guardarEnArchivo(ARCHIVO, 1);
                printf("Fecha actualizada a %02d/%02d/%04d.\n",
                       inventario[idx].diaCad, inventario[idx].mesCad, inventario[idx].anioCad);
            }
        }
    } while (leerConfirmacion("Desea realizar otra actualizacion?"));
}

void revisarCaducidad(void)
{
    if (totalProductos == 0)
    {
        printf("\nNo hay productos registrados.\n");
        return;
    }

    int umbral = leerEnteroEnRango("\nMostrar productos que vencen en cuantos dias o menos?: ", 0, 365);
    int alertas = 0;

    printf("\n=== CONTROL DE CADUCIDAD (Umbral: %d dias) ===\n", umbral);
    for (int i = 0; i < totalProductos; i++)
    {
        int dias;
        calcularEstadoCaducidad(&inventario[i], &dias);
        if (dias < 0)
        {
            printf("[VENCIDO] %s (%s) -> Caduco el %02d/%02d/%04d (hace %d dias)\n",
                   inventario[i].nombre, inventario[i].codigo,
                   inventario[i].diaCad, inventario[i].mesCad, inventario[i].anioCad, -dias);
            alertas++;
        }
        else if (dias <= umbral)
        {
            printf("[POR VENCER] %s (%s) -> Vence el %02d/%02d/%04d (en %d dia(s))\n",
                   inventario[i].nombre, inventario[i].codigo,
                   inventario[i].diaCad, inventario[i].mesCad, inventario[i].anioCad, dias);
            alertas++;
        }
    }

    if (alertas == 0)
        printf("No hay productos vencidos ni dentro del umbral indicado.\n");
}

void revisarExistenciasBajas(void)
{
    if (totalProductos == 0)
    {
        printf("\nNo hay productos registrados.\n");
        return;
    }

    int alertas = 0;
    printf("\n=== CONTROL DE EXISTENCIAS BAJAS ===\n");
    for (int i = 0; i < totalProductos; i++)
    {
        calcularEstadoStock(&inventario[i]);
        if (inventario[i].cantidad < inventario[i].stockMinimo)
        {
            int faltan = inventario[i].stockMinimo - inventario[i].cantidad;
            printf("[REPOSICION] %s (%s) -> Actual: %d | Minimo: %d | Faltan: %d\n",
                   inventario[i].nombre, inventario[i].codigo,
                   inventario[i].cantidad, inventario[i].stockMinimo, faltan);
            alertas++;
        }
    }

    if (alertas == 0)
        printf("Todos los productos estan en o por encima de su stock minimo.\n");
}
