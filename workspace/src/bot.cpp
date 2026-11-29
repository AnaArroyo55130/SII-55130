#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "DatosMemCompartida.h"
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>

int main(int argc,char* argv[])
{
	int i;
	DatosMemCompartida* dat;
	char *direccion;
	int fd;
	
	fd=open("/tmp/fichero_memoria", O_RDWR);
	if (fd == -1)
	{
		perror("Error al abrir el archivo"); 
		return 1;
	}
	direccion=(char*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (direccion == MAP_FAILED)
	{
		perror("Error en la proyeccion mmap"); 
		return 1;
	}
	close(fd);
	dat=(DatosMemCompartida*)direccion;

	while(1)
	{
		
		float yEsfera = dat->esfera.centro.y;
		float yRaqueta = dat->raqueta1.y1; 
		
		usleep(25000);
		// X3 Completar la lógica
		if (yEsfera > yRaqueta + 0.15f){ 	
			dat->accion=1; //subir
			}
		else if (yEsfera < yRaqueta - 0.15f){
			dat->accion=-1; //bajar
			}
		else{
			dat->accion=0; //quieta
			}
			
			
		// dat->jugador, por ejemplo, accede al identificador del jugador
	}
	
	return 0;
}
