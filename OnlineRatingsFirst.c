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

	int items;
	int count;
	if (world_rank == 0)
	{
		if (argc < 3) //If there is a weird amount of arguements show an error
		{
			printf("Arguement Error. Items Count");
			MPI_Abort(MPI_COMM_WORLD,1);
		}
		items = atoi(argv[1]); //Giving items and count a value from arguements
		count = atoi(argv[2]);

		for (int i=1; i < world_size; i++)
		{
			MPI_Send(&items, 1, MPI_INT, i, 0, MPI_COMM_WORLD);
			MPI_Send(&count, 1, MPI_INT, i, 0, MPI_COMM_WORLD);
			//Send items and count from process 0 to all other processes in the COMM_WORLD
			//using a tag of 0. i represents each process destination
		}
	}
	else //If the process has a rank other than 0
	{
		MPI_Recv(&items, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		MPI_Recv(&count, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		//All Processes Receive the item and count values from process 0
		//tag=0
	}

	int rows_per_proc = items / world_size;			//rows per proc is the amount of rows each processor works on. Total rows/Processors splits the row
	int start_row = world_rank * rows_per_proc;		//rows per proc * the process number is the start row. (ex, 5 rows. 5 processors. Starts at 0,5,10,15,20)
	int end_row;
	if (world_rank == world_size - 1)			//end row to catch all remaining rows that are not even (ex, 0-4,5-9,10-14,15-19,20-22)
	{
		end_row=items;
	}
	else
	{
		end_row = start_row + rows_per_proc;
	}

	int local_rows = end_row-start_row; //amount of rows given to the processor
	int *local_arr = malloc(local_rows * count * sizeof(int)); //allocate enough memory to hold count*rows ints
	if (local_arr == NULL)
	{
		printf("Rank %d: Memory allocation error\n",world_rank);
		MPI_Abort(MPI_COMM_WORLD, 2);
	}

	srand(time(NULL) + world_rank); //different seeding for each rank for random generation
	for (int i=0; i< local_rows; i++)
	{
		for (int j=0;j<count;j++)
		{
			local_arr[i*count+j]=rand()%5 + 1; //give each spot a random number 1-5		goes through the 2d array
		}
	}

	double *local_averages = malloc(local_rows * sizeof(double)); //allocate memory for the an array to keep track of the local average
	for (int i = 0; i< local_rows; i++)	//each processor finds their average
	{
		double rowTotal = 0.0;
		for (int j = 0; j < count; j++)
		{
			rowTotal += local_arr[i*count+j]; //adds all numbers in the row together to get total score (rowtotal)
		}
		local_averages[i]=rowTotal/count;		//divids the rowtotal by the amount of spots in the row to find the average
	}

	if (world_rank == 0)	//rank 0 places their averages in the array
	{
		double *all_averages = malloc(items * sizeof(double));  //all averages is the major array that holds all the averages across all info.
		for (int i=0;i<local_rows; i++)
		{
			all_averages[i] = local_averages[i];	//places rank 0 info into array first and preps rank 0 to receive all other processor information
		}
		for (int source = 1; source <world_size; source++)	//prepping to send each average 1 by 1
		{
			int source_start = source * rows_per_proc;	//all_averages needs to lable the position to start each array at. (ex. process 2 has rows 5-9. so it needs to send to all_averages starting at source_start=5)
			int source_end;
			if (source == world_size - 1)
			{
				source_end = items;			//last processor ends at the last item
			}	
			else
			{
				
				source_end = source_start + rows_per_proc;	//all other processes end at the start+amount of rows
			}
			int source_rows = source_end - source_start;		//number of rows
		
			MPI_Recv(&all_averages[source_start], source_rows, MPI_DOUBLE, source, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE); //gets array from each processor that starts are source start and includes source_rows rows
		}
		qsort(all_averages, items, sizeof(double), compare_doubles);

		for (int i=0; i < items; i++)
		{
			printf("Row %d Average is %.1f\n", i+1, all_averages[i]);		//print averages with one decimal
		}
		free(all_averages);
	}
	else
	{
		MPI_Send(local_averages, local_rows,MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);     //send the local averages to rank 0 if you are not rank 0
	}
	double t2 = MPI_Wtime();
	printf("MPI run time: %4.1f\n", t2-t1);
	free(local_arr);
	free(local_averages);		//clear memory

	MPI_Finalize();
	return 0;
}

int compare_doubles(const void *a, const void *b)
{
	double arg1=*(const double *)a;
	double arg2 = *(const double *)b;

	if (arg1 <arg2) return -1;
	if (arg1>arg2) return 1;

