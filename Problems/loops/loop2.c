// A student wasn't satisfied with his marks and reviewed his paper.
// In that he found a strange fashion that for all his marks other than the last one has got incremented in a specific manner.
// The marks of even places got incremented by 4 whereas marks at odd places got incremented by 3.
// Use pointer to access the marks within the array and print the updated marks.
// for hint type "hint"

#include <stdio.h>
int main()
{
    int marks[5] = {100, 88, 86, 97, 90};
    int *ptr = marks;
    while (ptr <= &marks[3]) //condition to run it till second last element using pointer
    {
        int index = ptr - marks;
        if (index % 2 == 0) { //even
            *ptr = *ptr - 4;
        }

        else { //odd
            *ptr = *ptr - 3;
        }
        ptr++;
    }
    for (int i = 0; i < 5; i++)
    {
        printf("the updated marks are %d\n", marks[i]);
    }
    return 0;
}
