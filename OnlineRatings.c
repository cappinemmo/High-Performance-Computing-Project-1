#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
int compare_doubles(const void *a, const void *b);

int main(int argc, char *argv[])
{	
	double t1 = MPI_Wtime();
	MPI_Init(&argc,&argv); //starting the MPI
			       //
	int world_rank;
	int world_size;
	MPI_Comm_rank(MPI_COMM_WORLD, &world_rank); //Rank= ID for the processor
	MPI_Comm_size(MPI_COMM_WORLD, &world_size); //Size = number of processors
	
	srand(time(NULL)+world_rank);
	int items, count, rowCount;

	if (world_rank == 0)
	{
		if (argc < 3) //If there is a weird amount of arguements show an error
		{
			printf("Arguement Error. Items Count");
			MPI_Abort(MPI_COMM_WORLD,1);
		}
		items = atoi(argv[1]); //Giving items and count a value from arguements
		count = atoi(argv[2]);
		rowCount= items/(world_size-1);

		int *fullArray = malloc(items * count * sizeof(int));
		for (int i=0; i < items; i++)
		{
                	for (int j=0;j<count;j++)
                	{
                      		fullArray[i*count+j]=rand()%5 + 1; //give each spot a random number 1-5         goes through the 2d array
                	}
        	}
		printf("Done Randomizing\n");

		for (int dest = 1; dest <world_size;dest++)  //loop that calculates what setions of the main array each process gets
		{
			int startRow=(dest-1) * rowCount;
			int endRow;

			if (dest==world_size -1)
			{
				endRow=items;		//last core gets last rows
			}
			else
			{
				endRow=startRow+rowCount;
			}

			int numSendRows = endRow-startRow;

			MPI_Send(&numSendRows, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
			MPI_Send(&count, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
			MPI_Send(&fullArray[startRow * count],numSendRows*count, MPI_INT, dest, 0, MPI_COMM_WORLD);
		//send the amount of collums, the amount of rows, and the array starting at the right spot along with the correct number of items to send
		}
		printf("Messages sent\n");
		double *allAverages = malloc(items * sizeof(double));
		
		//recv each array from the processors and place it into the right location in the main array
		for (int source=1; source<world_size; source++)
		{
			int sourceStart=(source-1) * rowCount;
			int sourceEnd;

			if (source==world_size-1)
			{
				sourceEnd=items;		//last core gets the last collumns
			}
			else
			{
				sourceEnd=sourceStart+rowCount;
			}

			int sourceRows = sourceEnd - sourceStart;
			MPI_Recv(&allAverages[sourceStart],sourceRows,MPI_DOUBLE,source,0,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
//This Recv is tricky. It recvs from all processors but checking them one by one with source. It recieves an array of values consisting of sourcerows (Same as numsendrows) it places those into allAverages starting at the cources start location. 
		}
		printf("Messages received\n");
		qsort(allAverages, items, sizeof(double), compare_doubles); //sort the final array
		printf("Messages sorted\n");
		for (int i =0; i <items; i++)  //print the array
		{
			printf("Row %d Average is %.1f\n", i+1, allAverages[i]);
		}

		free(allAverages);
		free(fullArray);
	}
	else //all the processors do this stuff
	{
		MPI_Recv(&rowCount, 1, MPI_INT, 0, 0, MPI_COMM_WORLD,MPI_STATUS_IGNORE);
		MPI_Recv(&count, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		//recieve the rows and collumns amount
		int *localArr = malloc(rowCount*count*sizeof(int));
		//array to be filled
		MPI_Recv(localArr,rowCount*count,MPI_INT,0,0,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
		//filled the local array with the right number of spots. Location is LocalArr, number of sports iis rowcount*count
		double *localAverages=malloc(rowCount*sizeof(double));
		//simple loop to collect averages in each row of LocalArr and store that in LocalAverages
		for(int i = 0; i< rowCount; i++)
		{
			double rowTotal=0.0;
			for (int j=0;j<count;j++)
			{
				rowTotal+=localArr[i*count+j];
			}
			localAverages[i]=rowTotal/count;
		}
		//send the "rowCount" amount of averages back to the main node
		MPI_Send(localAverages,rowCount,MPI_DOUBLE,0,0,MPI_COMM_WORLD);

		free(localArr);
		free(localAverages);
	}

	double t2=MPI_Wtime();
	if (world_rank ==0)
	{
		printf("MPI Runtime: %4.4f seconds\n", t2-t1);
	}

	MPI_Finalize();
	return 0;
}

int compare_doubles(const void *a, const void *b)
{
	double arg1 = *(const double *)a;
	double arg2 = *(const double *)b;
	if (arg1 < arg2) return -1;
	if (arg1 > arg2) return 1;
	return 0;
}
