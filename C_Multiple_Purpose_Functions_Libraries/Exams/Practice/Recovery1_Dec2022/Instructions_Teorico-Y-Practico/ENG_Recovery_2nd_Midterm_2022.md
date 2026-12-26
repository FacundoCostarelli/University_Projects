# Translated Text - Hoja1.jpeg to Hoja4.jpeg

**Universidad Tecnológica Nacional — Facultad Regional Buenos Aires — Electronic Engineering Department**
**Computer Science I (Informática I) — 2nd Midterm make-up exam — 2022**

| Surname and names | Student ID | # of sheets | Professor |
|---|---|---|---|
| | | | |

***General rules:***
Number the sheets you hand in. **Read each question carefully and ask about any doubts of interpretation that may arise.** Write the total number of sheets on the first one. Each sheet must be identified with: names, surname, student ID and name of the course professor. ***Please hand in this sheet and the rest of the exam paper together with your answers.***

## Theory section

1. State whether the following statements are true or false:

   | Statement | | |
   |---|---|---|
   | An instance of a program created with the `pthread_create` function has the same process ID (PID) as the process that originated it. | T | F |
   | Within a process there can be different threads of execution (several threads), which share the same memory space. | T | F |
   | We prevent a process from entering the Z state by properly releasing the resources from the parent process or by sending a SIGKILL signal to the process that ended. | T | F |

2. Draw a block diagram with the interaction between a client process and a server, and describe how it works.
3. What are the differences (in terms of the memory map) between structures, unions and bit fields? Give examples.

## Practice section

**1a.** Implement a function that adds the information of the patients who arrive at a doctor's office to a waiting queue. The queue must use self-referential structures to store that information.

Use the following structures to store the information:

```c
typedef struct Paciente
{
    char nombre[30];        // name
    int edad;               // age
    char obra_social[30];   // health insurance
} Paciente;

typedef struct Nodo
{
    Paciente paciente;
    struct Nodo* siguiente; // next
} Nodo;
```

Use the following prototype:

```c
int encolar(Nodo** cola_pacientes, Paciente paciente);
```

Parameters:
- `cola_pacientes`: queue of patients stored using self-referential structures.
- `paciente`: data of the patient to add to the queue.

Return value:
- ERROR (-1) in case of error.
- EXITO (0) if the patient was queued successfully.

**1b.** Implement a function that adds the information of the patients who arrive at a doctor's office to a dynamic waiting array.

Use the following structure to store the information:

```c
typedef struct Paciente
{
    char nombre[30];
    int edad;
    char obra_social[30];
} Paciente;
```

Use the following prototype:

```c
int agregar(Paciente** pacientes, int* cantidad_pacientes, Paciente paciente);
```

Parameters:
- `pacientes`: patients stored using a dynamic array of structures.
- `cantidad_pacientes`: number of patients in the dynamic array.
- `paciente`: data of the patient to add to the queue.

Return value:
- ERROR (-1) in case of error.
- EXITO (0) if the patient was added successfully.

**2.** Implement a function that receives the queue or the dynamic array of patients and a list of health insurances, and saves in a text file the data of the patients whose health insurance is on the list. The same structures defined in exercise 1a or 1b, as applicable, must be used. Neither the queue nor the dynamic array may be modified in any way by this function. The text file must be in CSV format, that is, it must have one row per patient, and the information of each patient must be separated by commas (',').

Use the following prototype if you previously did **exercise 1a**:

```c
int filtrar(Nodo* cola_pacientes, char** obras_sociales, int cantidad_obras_sociales, char* nombre_archivo);
```

Parameters:
- `cola_pacientes`: queue of patients stored using self-referential structures.
- `obras_sociales`: list of health insurances stored as an array of strings.
- `cantidad_obras_sociales`: number of health insurances on the list.
- `nombre_archivo`: name of the file to generate.

Return value:
- ERROR (-1) in case of error.
- The number of patients saved in the file if it could be generated successfully.

Use the following prototype if you previously did **exercise 1b**:

```c
int filtrar(Pacientes* pacientes, int cantidad_pacientes, char** obras_sociales, int cantidad_obras_sociales, char* nombre_archivo);
```

Parameters:
- `pacientes`: array of patients.
- `cantidad_pacientes`: number of patients in the array.
- `obras_sociales`: list of health insurances stored as an array of strings.
- `cantidad_obras_sociales`: number of health insurances on the list.
- `nombre_archivo`: name of the file to generate.

Return value:
- ERROR (-1) in case of error.
- The number of patients saved in the file if it could be generated successfully.

**3.** Implement a program that receives the name of a binary file and a list of health insurances as command line arguments (`main`). It must then continuously show the user a menu with the following three options:

- Add a new patient to the waiting queue or dynamic array from the standard input (stdin).
- Print all the patients on the screen (stdout).
- Generate a text file (with the same name as the one given in the command line) with the patients filtered by health insurance.

Use the functions developed in the previous items for each option of the menu.

Example:

```
$ ./programa mi_archivo.bin osplad osecac oscomm
Main menu:
1. Add a new patient (from stdin).
2. Print all the patients and their information to the standard output (stdout).
2. Generate a text file with the patients filtered by health insurance.
Choose an option (1, 2 or 3):
```

### Implementation notes

- Choose and implement exercise 1a **or** exercise 1b. **Implementing both will not add points to the evaluation.**
- State how to compile and link all the source files (`.c`) developed.
- Put what is relevant in the corresponding header file (`.h`).
- Comment the code properly.
- Do not use global variables.
- No function may exceed 40 lines of code.
- Check all the error conditions.
- Use symbolic constants (`#define`) for the constants.
- Make proper use of memory.

### Passing condition

- Theory section: 2 exercises correctly solved.
- Practice section: 2 exercises correctly solved + 1 exercise correctly outlined **without conceptual errors**.

Duration of the exam: 1:45 hours.
