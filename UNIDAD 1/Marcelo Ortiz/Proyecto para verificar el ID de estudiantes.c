#include <stdio.h>              // trabaja con el E/S estándar (printf, scanf, fgets, fopen, fprintf, fclose).
#include <stdlib.h>             //  utilidades estándar del sistema.
#include <string.h>             // habilita funciones de cadenas (strlen, strcmp, strcpy, strcspn).
#include <ctype.h>              //  habilita clasificación de caracteres (isdigit).
#include <direct.h>             //  habilita creación de directorios en Windows (_mkdir).
#define CARPETA "ESTUDIANTE_CRUD" // constante simbólica evita repetir texto fijo y facilita cambios
#define ARCHIVO "ESTUDIANTE_CRUD/ESTUDIANTE CRUD.txt" // centraliza la ruta completa del archivo

typedef struct                  // RF01: define un tipo de dato compuesto para agrupar los datos de un estudiante.
{
    char id[10];                // Almacena ID de 9 caracteres
    char apellidos[50];         // Cadena para los apellidos del estudiante
    char nombres[50];           // Cadena para los nombres del estudiantes
    char correo[80];            // Cadena para el correo institucional
    float notaP1;               // Nota decimal del primer parcial
    float notaP2;               // Nota decimal del segundo parcial
    float notaP3;               // Nota decimal del tercer parcial
    float promedio;             // Promedio calculado de las tres notas
    char estado[15];            // Estado académico "APROBADO" o "NO APROBADO"
} Estudiante;                   // estructura.

void crearCarpeta(void);        // declara función sin parámetros ni retorno para crear la carpeta.
void limpiarBuffer(void);       // declara función para vaciar caracteres sobrantes del teclado.
int validarID(char id[]);       // declara función que valida el ID y retorna 1 válido o 0 inválido.
int validarCorreo(char correo[]); // declara función que valida el dominio @espe.edu.ec.
float ingresarNota(char mensaje[]); // declara función que pide y valida una nota entre 0 y 20.
void calcularPromedio(Estudiante *e); // recibe puntero a Estudiante para modificar promedio y estado.
void registrarEstudiante(void); // declara función principal que captura, calcula y guarda un registro.

int main()                      // entrada del programa
{
    char continuar;             // para guardar la respuesta del usuario S o N.
    crearCarpeta();             // crea la carpeta destino antes de intentar guardar registros.
    do
    {
        registrarEstudiante();  // Ejecuta el registro completo de un estudiante.
        printf("\nDesea registrar otro estudiante? (S/N): "); // Pregunta si desea continuar.
        scanf(" %c", &continuar); // Lee un carácter
        limpiarBuffer();        // limpia '\n' o restos en stdin para no afectar próximas lecturas.
    } while (continuar == 'S' || continuar == 's'); // Repite si responde 'S' o 's'
    printf("\nFin del programa.\n");
    return 0;
}

void crearCarpeta(void)         // Implementación de crearCarpeta
{
    _mkdir(CARPETA);            // Crea la carpeta en el directorio de trabajo
}

void limpiarBuffer(void)        // Implementación de limpiarBuffer para entradas limpias.
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) // Lee y descarta caracteres
    {
    }
}

int validarID(char id[])        // Implementación de validarID
{
    int i;                      // Contador para recorrer los caracteres del ID.
    if (strlen(id) != 9)        // Verifica que la longitud exacta sea 9 caracteres.
        return 0;               // Retorna 0 si no tiene 9 caracteres.
    if (id[0] != 'L' && id[0] != 'l') // Verifica que el primer carácter sea L o l.
        return 0;               // Retorna 0 si no empieza con L.
    for (i = 1; i < 9; i++)     // Recorre las posiciones 1 a 8
    {
        if (!isdigit(id[i]))    // Comprueba que sea un dígito numérico
            return 0;           // Retorna 0 si encuentra algún carácter no numérico.
    }
    id[0] = 'L';
    return 1;                   // Retorna 1 indicando que el ID cumple con todo
}

int validarCorreo(char correo[]) //validar el Correo
{
    char dominio[] = "@espe.edu.ec"; // Dominio institucional requerido.
    int lc = strlen(correo);
    int ld = strlen(dominio);   //  dominio "@espe.edu.ec"
    if (lc <= ld)               // Evita que se acepte solo "@espe.edu.ec" sin nombre de usuario antes
        return 0;
    return strcmp(correo + lc - ld, dominio) == 0; // Compara si coincide
}

float ingresarNota(char mensaje[]) // ingresarNota
{
    float nota;                 // Almacena temporalmente la nota ingresada.
    do                          // Repite si esta fuera del rango válido
    {
        printf("%s", mensaje);
        scanf("%f", &nota);     // Lee el número flotante de nota
        limpiarBuffer();
        if (nota < 0 || nota > 20) // Comprueba si la nota está por debajo de 0 o por encima de 20
            printf("ERROR: La nota debe estar entre 0 y 20.\n"); // Informa el error de rango.
    } while (nota < 0 || nota > 20); // Funciona hasta obtener una nota válida.
    return nota;
}

void calcularPromedio(Estudiante *e) // calcularPromedio
{
    e->promedio = (e->notaP1 + e->notaP2 + e->notaP3) / 3.0; //3.0 fuerza división flotante.
    if (e->promedio >= 14)
        strcpy(e->estado, "APROBADO"); // "APROBADO"  si promedio >= 14.
    else                        // Caso contrario (promedio menor a 14).
        strcpy(e->estado, "NO APROBADO"); // NO APROBADO
}

void registrarEstudiante(void) // registrarEstudiante
{
    FILE *archivo;              // Puntero de archivo en.txt
    Estudiante e;               // Variable de Estudiante.
    printf("\n========================================\n");
    printf("      REGISTRO DE ESTUDIANTE ESPE\n");
    printf("========================================\n");
    do
    {
        printf("Ingrese ID (Ej. L00007077): "); // Solicita el ID
        scanf("%9s", e.id);     //%9s" limita la lectura a 9 chars
        limpiarBuffer();
        if (!validarID(e.id))   // Evalúa si el ID es inválido.
            printf("ERROR: Formato de ID incorrecto.\n");
    } while (!validarID(e.id));
    printf("Ingrese apellidos: ");
    fgets(e.apellidos, sizeof(e.apellidos), stdin);
    e.apellidos[strcspn(e.apellidos, "\n")] = '\0';
    printf("Ingrese nombres: "); // Solicita los nombres.
    fgets(e.nombres, sizeof(e.nombres), stdin);
    e.nombres[strcspn(e.nombres, "\n")] = '\0';
    do
    {
        printf("Ingrese correo institucional: "); // Solicita el correo del estudiante.
        fgets(e.correo, sizeof(e.correo), stdin);
        e.correo[strcspn(e.correo, "\n")] = '\0';
        if (!validarCorreo(e.correo)) // Verifica si termina en @espe.edu.ec.
            printf("ERROR: El correo debe terminar en @espe.edu.ec\n"); // Avisa si no cumple el dominio.
    } while (!validarCorreo(e.correo)); // Repite hasta ingresar un correo válido.
    e.notaP1 = ingresarNota("Ingrese Nota P1: ");
    e.notaP2 = ingresarNota("Ingrese Nota P2: ");
    e.notaP3 = ingresarNota("Ingrese Nota P3: ");
    calcularPromedio(&e);
    printf("\nPromedio: %.2f\n", e.promedio); // Muestra en pantalla el promedio con 2 decimales.
    printf("Estado  : %s\n", e.estado); // Muestra APROBADO o NO APROBADO.
    archivo = fopen(ARCHIVO, "a"); // abre en modo "a" para añadir sin borrar registros previos.
    if (archivo == NULL)        // verifica si fopen falló antes de escribir.
    {
        printf("ERROR: No se pudo abrir el archivo.\n"); // Informa que no se pudo abrir el archivo
        return;
    }
    fprintf(archivo,
            "%s|%s|%s|%s|%.2f|%.2f|%.2f|%.2f|%s\n", // Formato delimitado por
            e.id,               // ID
            e.apellidos,        // apellidos
            e.nombres,          // nombres
            e.correo,           //  correo
            e.notaP1,           // nota P1
            e.notaP2,           // nota P2
            e.notaP3,           // nota P3
            e.promedio,         // promedio
            e.estado);          //  estado
    fclose(archivo);            // cierra el archivo para liberar recursos y guardar cambios en disco.
    printf("Registro guardado correctamente.\n"); // Confirma que el registro quedó almacenado.
}
