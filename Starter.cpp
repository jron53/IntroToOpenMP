#include <stdio.h>  
#include <iostream>  
#include <omp.h>  
#include <random>
#include <chrono>
#include<thread>
#define NUM_THREADS 4
#define NPOINTS 1000
#define MXITR 1000
struct d_complex {
	double r; double i;
};
struct d_complex c;
int numoutside = 0;
void testpoint(struct d_complex c) {
	struct d_complex z;
	int iter;
	double temp;
	z = c;
	for (iter = 0; iter < MXITR; iter++) {
		temp = (z.r * z.r) - (z.i * z.i) + c.r;
		z.i = z.r * z.i * 2 + c.i;
		z.r = temp;
		if ((z.r * z.r + z.i * z.i) > 4.0) {
#pragma omp atomic
			numoutside++;
			break;
		}
	}
}

void mandelbrot() {
	int i = 0, j = 0;
	double area, error, eps = 1.0e-5;
#pragma omp parallel for default(shared) private(c,j) firstprivate(eps) // we learn from this that since eps is initialized outside the parallel region but used as a separate variable in each thread, it is imperative to use firstprivate
	// We also learn that the default shared variable will not work here, since c is modified in each thread, so we need to use private. Moreover, j is private as well, since it is used in the inner loop and thus is a separate variable in each thread.
	for(i=0; i < NPOINTS; i++) {
		for (j = 0; j < NPOINTS; j++) {
			c.r = -2.5 + 2.5 * double(i) / (double)NPOINTS + eps;
			c.i = 1.125 * double(j) / double(NPOINTS) + eps;
			testpoint(c);
		}
	}
	area = 2.0 * 2.5 * 1.125 * double(NPOINTS * NPOINTS - numoutside) / double(NPOINTS * NPOINTS);
	error = area / double(NPOINTS);
	std::cout << "Area of Mandelbrot set is approximately: " << area << std::endl;
	std::cout << "Error is approximately: " << error << std::endl;
}
static long num_steps = 100000;
double step;
void parralel_pi() {

	// TODO redo this without false sharing
	//now redo this with parallelized loops and reduction statement
	double sum = 0.0;
	double pi = 0.0;
	step = 1.0 / (double)num_steps;
	omp_set_num_threads(NUM_THREADS);
	int nthreads;
#pragma omp parallel
	{
		double x;
#pragma omp for reduction(+:sum)
		for (int i = 0; i < num_steps; i++) {
			x = (i + 0.5) * step;
			sum += 4.0 / (1.0 + x * x);
		}
	}
	pi = sum * step;

	std::cout << "Pi is approximately: " << pi << std::endl;

	//TODO: check the result with the serial version
	double serial_sum = 0;
	for (int i = 0; i < num_steps; i++) {
		double x = (i + 0.5) * step;
		serial_sum += 4.0 / (1.0 + x * x);
	}
	std::cout << "Serial Pi is approximately: " << serial_sum * step << std::endl;
}

double measure_temperature(double temperature, bool ac_status) { // for my purposes, i'm transferring the AC status to know if the temperature should go up or down
	std::mt19937_64 rng(std::chrono::high_resolution_clock::now().time_since_epoch().count());
	std::uniform_real_distribution<double> dist(0.0, 0.5);
	// Generate a random number
	double change = dist(rng);
	if (ac_status == true) {
		change = -change; // if the AC is on, I want the temperature to go down
	}
	return temperature + change;
}

void flip_switch(bool* ac_status, double temperature) { // here we will flip the AC switch if needed
	if ((temperature >= 25.0 && *ac_status== false)||(temperature <= 18.0 && *ac_status == true)) {
		*ac_status = (!(*ac_status));
	}
}
void AC() { // a program that simulates a sensor and an AC unit as different threads
	// I would assume that the measure_temperature function could be changed in the future to use real sensors. likewise, inside the flip_switch function one would, in the future, insert a command from whatever API the real switch uses. 
	double temperature = 22.5; // some starting value
	bool ac_status = false; // at first, the AC is off
	while (true) {
#pragma omp parallel default(shared)
		{
#pragma omp sections
			{
#pragma omp section
				temperature = measure_temperature(temperature, ac_status);
#pragma omp section
				flip_switch(&ac_status, temperature);
			}
		}
	// parallel section ends here
	std::cout << "temperature: " << temperature << " AC status: " << ac_status << "\n";
	std::this_thread::sleep_for(std::chrono::seconds(1));
	}
}


int main() {
	//parralel_pi();
	AC();
	return 0;
}