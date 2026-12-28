// Students need only the aggregate of marks, so declaraing each subject marks individually and then adding them is wastage of time.
// Find a more effective way which takes only the marks as input of an specific data structure and serves the purpose.
// For hint type "hint"

#include <stdio.h>

int main()
{
    int NumSub;
    int i;
    int aggregate = 0;
    printf("enter the number of subjects: \n");
    scanf("%d", &NumSub);
    printf("--------------------------\n");
    if (NumSub <= 0) return 1;

    int marks[NumSub]; //declare the data structure required

    for (i = 0; i < NumSub; i++)
    {
        //scan the required data structure that holds the marks obtained
        scanf("%d", &marks[i]);
    }

    printf("\nPrinting marks obtained: \n\n");

    for (i = 0; i < NumSub; i++)
    {
        printf("%d\n", marks[i]);
    }

    for (i = 0; i < NumSub; i++)
    {
        aggregate += marks[i];
    }
    printf("\nTotal marks obatained is : %d\n", aggregate);

    return 0;
}
