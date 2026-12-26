# Translated Text - 2ndRecovery-2ndMidterm-Info1.pdf

**UTN.BA — Computer Science I (Informática I) — February 22, 2023**
**2nd Midterm — Make-up exam**

| Surname and names | Student ID | # of sheets | Professor |
|---|---|---|---|
| | | | |

**General rules**
Number the sheets you hand in. **Read each question carefully and ask about any doubts of interpretation that may arise.** Write the total number of sheets on the first one. Each sheet must be identified with: first name, surname, student ID. ***Please hand in this sheet and the rest of the exam paper together with your answers.***

We want to design a client-server program to distribute random versions of the Computer Science I exams. It works as follows: the students have a client program and the teacher has a server program. Each student must open the program and enter their student ID (`legajo`) and national ID number (`DNI`). This information is sent to the server, which returns a file if both data match, or blocks the download attempts of that student ID for up to 5 minutes, reporting the error. The features of both programs are described below.

**Server program:** it runs on the teacher's computer. It must open a file called `alumnos.dat`, which contains a number of `alumno` (student) structures like the following one:

```c
struct alumno
{
    int legajo;         // student ID
    int DNI;            // national ID number
    char nombre[20];    // first name
    char apellido[20];  // surname
    int repartido;      // exam already handed out
    int banned;
};
```

When it starts, it must load all the structures of the file into memory and initialize the value of `repartido` and `banned` to FALSE.
As it receives connection requests, it must:

1. Validate that the student is on the list. Otherwise it closes the connection.
2. Validate that the student ID and the DNI match. Otherwise it closes the connection and sets `banned` to TRUE.
3. Validate that `banned` is FALSE. Otherwise it closes the connection.
4. If the previous validations are passed, it must send the random exam file. To do so, it must generate a pseudo-random number between 1 and 4 and send a file called `TX.tar.gz`, where the X is replaced by the generated number. It must also increase the value of `repartido` by one.

*Page 1 of 2*

**Client program:** the program that the student runs. It receives the student ID and the DNI of the student from the command line, connects to a preloaded URL and sends the student's information. It waits for a response and acts accordingly.
Tip: you can use "loopback" to test your work.

The use of the socket handling libraries provided by the course is recommended.

```c
int conectar (int port, char dest []);
// connects to the destination host:port. Returns the corresponding socket, or -1 in case of error

int Open_conection (struct sockaddr_in *, int port);
// Function that creates the connection on the server. It receives an empty sockaddr_in structure and
// fills it with the connection information. Returns the corresponding auxiliary socket, or -1 in case of error

int Aceptar_pedidos (int);
// Function that accepts an incoming connection. It receives the auxiliary socket for accepting
// connections and returns the socket used to exchange information
```

## Theory

1. Explain in your own words what a thread is.
2. What information do I need to interconnect two processes on different servers?
3. How does the operating system know that an incoming connection request must be passed on to a given process?
4. What is the purpose of the `listen()` function?
5. What is the difference between SIGKILL and SIGTERM?

*Page 2 of 2*
