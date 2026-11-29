// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <cstdio>
#include <errno.h>


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{

  	if (fd_estado >=0) close(fd_estado);
  	if(fd_teclas >=0) close (fd_teclas);
  	unlink("/tmp/fifo_estado");
  	
  	if (fd_logger >= 0) {
    		close(fd_logger);
    		fd_logger = -1;
	}
}

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	
	
	// Leer tecla enviada por cliente
	/*char tecla_cad[16];
	if (fd_teclas >= 0) {
		ssize_t n_leidos = read(fd_teclas, tecla_cad, sizeof(tecla_cad) - 1);
		if (n_leidos > 0) {
			tecla_cad[n_leidos] = '\0';
			unsigned char key;
			if (sscanf(tecla_cad, "%c", &key) == 1) {
				if (key == 's') jugador1.velocidad.y = -4;
				if (key == 'w') jugador1.velocidad.y = 4;
				if (key == 'l') jugador2.velocidad.y = -4;
				if (key == 'o') jugador2.velocidad.y = 4;
			}
		}
	}*/
	
	
	//Mover
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		char mensaje[100];
		sprintf(mensaje, "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
		if (fd_logger >= 0) {
			write(fd_logger, mensaje, strlen(mensaje));
		}
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		char mensaje[100];
		sprintf(mensaje, "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
		if (fd_logger >= 0) {
			write(fd_logger, mensaje, strlen(mensaje));
		}
	}
	
	if (puntos1>= 3)
	{
	  printf("Ha ganado el jugador 1\n");
	  exit(0);
	}
	
	if (puntos2>= 3)
	{
	  printf("Ha ganado el jugador 2\n");
	  exit(0);
	}
	
	//Actualizar datos compartidos
	/*memoria->esfera=esfera;
	memoria->raqueta1=jugador1;
	
	//Ejecutar accion bot
	if(memoria->accion==1)
	{
		jugador1.y1 +=0.1;
		jugador1.y2 +=0.1;
	}
	else if (memoria->accion==-1)
	{
		jugador1.y1 -=0.1;
		jugador1.y2 -=0.1;
	}
	
	char tecla_cad[16];
	if (fd_teclas >= 0) {
		ssize_t n_leidos = read(fd_teclas, tecla_cad, sizeof(tecla_cad) - 1);
		if (n_leidos > 0) {
			tecla_cad[n_leidos] = '\0';
			unsigned char key;
			if (sscanf(tecla_cad, "%c", &key) == 1) {
				if (key == 's') jugador1.velocidad.y = -4;
				if (key == 'w') jugador1.velocidad.y = 4;
				if (key == 'l') jugador2.velocidad.y = -4;
				if (key == 'o') jugador2.velocidad.y = 4;
			}
		}
	}*/
	
	//enviar a cliente
	char cad[200];
	int n= sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d\n", esfera.centro.x, esfera.centro.y,jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2, puntos1, puntos2);
	
	if(fd_estado >=0 && n>0)
	{
	  write (fd_estado, cad, n);
	}

}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

void* hilo_comandos(void* d)
{
	CMundo* p = (CMundo*)d;
	p->RecibeComandosJugador();
	return NULL;
}

void CMundo::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	//tuberia FIFO
	//fd_FIFO = open("FIFO", O_WRONLY);
	
	//int fd = open("/tmp/fichero_memoria", O_RDWR |O_CREAT, 0666);
	//ftruncate(fd, sizeof(DatosMemCompartida));
	//memoria = (DatosMemCompartida*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ |PROT_WRITE, MAP_SHARED, fd, 0);
	//close(fd);
	
	
	//tuberia servidor -> cliente Escritura
	unlink("/tmp/fifo_estado");
	mkfifo("/tmp/fifo_estado", 0666);

	//tuberia cliente -> servidor Lectura no bloqueante
	unlink("/tmp/fifo_teclas");
	mkfifo("/tmp/fifo_teclas", 0666);

	fd_estado = open("/tmp/fifo_estado", O_WRONLY);
	fd_teclas = open("/tmp/fifo_teclas", O_RDONLY | O_NONBLOCK);
	
	pthread_create(&thid1, NULL, hilo_comandos, this);
	
	//tuberia logger
	fd_logger = open("/tmp/fifo_logger", O_WRONLY | O_NONBLOCK);

}

void CMundo::RecibeComandosJugador()
{
	while (1) {
		usleep(10);
		char cad[100];
		ssize_t n = read(fd_teclas, cad, sizeof(cad) - 1);
		if (n > 0) {
			cad[n] = '\0';
			unsigned char key;
			if (sscanf(cad, "%c", &key) == 1) {
				if (key == 's') jugador1.velocidad.y = -4;
				if (key == 'w') jugador1.velocidad.y = 4;
				if (key == 'l') jugador2.velocidad.y = -4;
				if (key == 'o') jugador2.velocidad.y = 4;
			}
		}
		else if (n == 0) {
			close(fd_teclas);
			fd_teclas = open("/tmp/fifo_teclas", O_RDONLY);
		}
	}
}

