#include <stdio.h>

int main(void)
{
    
    int value;
    int sum = 0;

    printf("Enter the number of values: ");
    printf("Enter the number of values: ");
    scanf("%d", &count);

    for (int i = 0; i < count; i++) {
        printf("Enter the values of values: ");
        scanf("%d", &value);
        sum += value;
    }

    printf("Sum is : %d\n", sum);

    if (count > 0) {
        printf("Average is %f\n", (double) sum / count);
    }

    return 0;
}
