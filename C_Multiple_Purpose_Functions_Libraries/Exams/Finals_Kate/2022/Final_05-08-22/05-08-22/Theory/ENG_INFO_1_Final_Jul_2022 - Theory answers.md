# Translated Text - INFO_1_Final_Jul_2022 - respuestas Theory.doc

**General rules**
Read each question carefully and ask about any doubts that may arise. The correct interpretation of the statement is part of the evaluation.
If you take the exam on paper, number the sheets you hand in. Write the total number of sheets on the first one. Each sheet must be identified with: first name, surname, student ID.
Please hand in this sheet together with the rest of your sheets.

## Theory section (time: 15 minutes)

**1) Briefly define what a library is and how it relates to header files.**

It is a set of functions that are already compiled and packed in a single file, which can be linked when the executable is generated; alternatively, the functions it contains can be referenced at run time, depending on whether we are working with static, shared or dynamic libraries. The header files let us know the prototypes of those functions.

**2) a) Justify the differences between the following declarations and initializations:**

```c
char *str = "Hello World";
char str[100] = "Hello World";
```

The first one is a pointer that points to a constant "Hello World", while the second one is an array of 100 positions whose content is "Hello World".

**b) Is it correct? Justify.**

```c
#include <string.h>

int main(void)
{
    char *str = "Hello World";
    strcpy(str, "Hello");
    return 0;
}
```

It is not correct, since `str` is a pointer that points to a constant "Hello World". The memory area where this constant is located is write-protected, and trying to write to it with `strcpy` will cause a segmentation fault.

**c) Given the following arrays, complete the attached table, knowing that array x starts at memory position 20, y at 40 and z at 60.**

The statement with the arrays is in [ENG_INFO_1_Final_050822.md](../Instructions/ENG_INFO_1_Final_050822.md), and the solved table in [ENG_Theoretical_Answers.txt](../Mi_Resolution/ENG_Theoretical_Answers.txt).
