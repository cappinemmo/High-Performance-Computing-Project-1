//#include <mpi.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
const int ITEMS = 5000000;
const int COUNT = 100;
int main()
{
	int *arr = malloc(ITEMS * COUNT * sizeof(int));
	if (arr==NULL)
	{
		printf("error allocating memory");
		return 1;
	}
	srand(time(NULL));
	int randnum;
	for (int i=0; i< ITEMS; i++)
	{
		for (int j=0; j<COUNT;j++)
		{
			randnum=rand()%5 + 1;
			arr[i*COUNT+j]=randnum;
			//printf("Row %d, Column %d, is %d\n",i,j,arr[i * COUNT + j]);
		}

	}
	
	for (int i=0;i<ITEMS;i++)
	{
		double rowTotal = 0.0;
		for (int j=0;j < COUNT; j++)
		{
			rowTotal += arr[i * COUNT + j];
	
		}
		printf("Row %d Average is %.1f\n", i, rowTotal/COUNT);
	}
	free(arr);
	return 0;
}


	//MPI_Init(NULL,NULL);
	//int rank;
	//int world;
	//MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	//MPI_Comm_size(MPI_COMM_WORLD, &world);

