// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include <iostream>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoServidor::CMundoServidor()
{
	Init();
}

CMundoServidor::~CMundoServidor()
{
	close(fd);
	servidor.Close();
	for(int i=0; i<=conexiones.size();i++){
		conexiones[i].Close();
	}
	/*close(fd_sc);
        unlink("FIFO_SC");
        close(fd_cs);*/
}

void* hilo_conexiones(void* d)
{
    CMundoServidor* p = (CMundoServidor*) d;
    p->GestionaConexiones();
    return NULL;
}

void* hilo_comandos(void* d)
{
      Cliente* a = (Cliente*) d;
      CMundoServidor* p = a->mundo;
      int indice = a->indice;
      delete a;
      pthread_detach(pthread_self());  //claramente la línea no es de cosecha propia, pero se supone que corrige errores que he detectado
      p->RecibeComandosJugador(indice);
      return NULL; //esto tampoco lo es, pero ayuda a que no se cierre toda al cerrar un cliente
}


void CMundoServidor::RecibeComandosJugador(int indice)
{
	pthread_mutex_lock(&mutex);
	Socket s = conexiones[indice];
	pthread_mutex_unlock(&mutex);

	while (1) {
		char tecla[100];
		if (s.Receive(tecla, sizeof(tecla)) < 0)
			break;                               // el cliente se ha desconectado

		unsigned char key;
		sscanf(tecla, "%c", &key);
		if (indice == 0) {                       // primer cliente -> jugador1
			if (key == 's') jugador1.velocidad.y = -4;
			if (key == 'w') jugador1.velocidad.y =  4;
		} else if (indice == 1) {                // segundo cliente -> jugador2
			if (key == 'l') jugador2.velocidad.y = -4;
			if (key == 'o') jugador2.velocidad.y =  4;
		}                                        // índices >= 2 -> no juegan, solo ven la partida
	}
}

void CMundoServidor::InitGL()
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
void CMundoServidor::OnDraw()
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

void CMundoServidor::OnTimer(int value)
{	
	//if(dat->accion == 1) OnKeyboardDown('o', 0, 0);
	//if(dat->accion == -1) OnKeyboardDown('l', 0, 0);
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	//dat->esfera = esfera;
	//dat->raqueta1 = jugador2;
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
		puntos2++;
		sprintf(buffer, "Jugador 2 marca 1 punto, lleva un total de %d puntos.", puntos2);
		write(fd, buffer, strlen(buffer)+1);

		if (puntos2 >= 3) {
			sprintf(buffer, "Jugador 2 gana la partida. Fin del juego.");
			write(fd, buffer, strlen(buffer)+1);
			close(fd);
			fd = -1;
			exit(0);
		}
		
		esfera.centro.x = 0.0f;
		esfera.centro.y = 0.0f;
	}

	if(fondo_dcho.Rebota(esfera))
	{
		puntos1++;
		sprintf(buffer, "Jugador 1 marca 1 punto, lleva un total de %d puntos.", puntos1);
		write(fd, buffer, strlen(buffer)+1);

		if (puntos1 >= 3) {
			sprintf(buffer, "Jugador 1 gana la partida. Fin del juego.");
			write(fd, buffer, strlen(buffer)+1);
			close(fd);
			fd = -1;
			exit(0);
		}
		
		esfera.centro.x = 0.0f;
		esfera.centro.y = 0.0f;
	}
	
	char cad[200];
	sprintf(cad,"%f %f %f %f %f %f %f %f %f %f %d %d", esfera.centro.x,esfera.centro.y, 		jugador1.x1,jugador1.y1,jugador1.x2,jugador1.y2,jugador2.x1,jugador2.y1,jugador2.x2,jugador2.y2, puntos1, puntos2);
	//write(fd_sc, cad, strlen(cad)+1);
	
	pthread_mutex_lock(&mutex);
	for (unsigned int i = 0; i < conexiones.size(); i++)
		if (activos[i])
			conexiones[i].Send(cad, sizeof(cad));
	pthread_mutex_unlock(&mutex);
}

void CMundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
	/*switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}*/
}

void CMundoServidor::Init()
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
	
//FIFO
	if ((fd=open("FIFO", O_WRONLY))<0) {
		perror("No puede abrirse el FIFO");
		exit(1);
	}
	
//BOT
	/*fd_bot = open("DatosMemCompartida.dat", O_RDWR | O_CREAT | O_TRUNC, 0666);
	ftruncate(fd_bot, sizeof(DatosMemCompartida));
	char *direccion;
	direccion=(char *)mmap(NULL, sizeof(DatosMemCompartida*), PROT_READ | PROT_WRITE, MAP_SHARED, fd_bot, 0);
	close(fd_bot);
	dat=(DatosMemCompartida*)direccion;
	dat->esfera = esfera;
	dat->raqueta1 = jugador2;*/
	
/*FIFO_SERVIDOR_CLIENTE
	unlink("FIFO_SC");
	
	if (mkfifo("FIFO_SC", 0600)<0) {
        perror("No puede crearse el FIFO entre servidor y cliente");
    	}
    
	if ((fd_sc=open("FIFO_SC", O_WRONLY))<0) {
		perror("No puede abrirse el FIFO");
		exit(1);
	}
	
//FIFO CLIENTE_SERVIDOR	
	if ((fd_cs=open("FIFO_CS", O_RDONLY))<0) {
		perror("No puede abrirse el FIFO entre cliente y servidor");
		exit(1);
	}
*/	

//Sockets

	signal(SIGPIPE, SIG_IGN);                    // corrige el problema de que al cerrar un cliente se cierre todo
	pthread_mutex_init(&mutex, NULL);
	char ip[] = "127.0.0.1";
	servidor.InitServer(ip, 10000);
	pthread_create(&thid_conexiones, NULL, hilo_conexiones, this);
	
}


void CMundoServidor::GestionaConexiones()
{
	while (1) {
		Socket s = servidor.Accept();            // bloqueante, solo bloquea a este hilo

		char nombre[50];
		if (s.Receive(nombre, sizeof(nombre)) <= 0)
			continue;                            // el cliente se fue antes de mandar el nombre

		pthread_mutex_lock(&mutex);
		int indice = -1;
		for (int i = 0; i < conexiones.size(); i++)
			if (!activos[i]) { indice = i; break; }      // reutilizamos un hueco libre

		if (indice < 0) {                                // no hay hueco: añadimos uno nuevo
			conexiones.push_back(s);
			nombres.push_back(nombre);
			activos.push_back(true);
			indice = conexiones.size() - 1;
		} else {
			conexiones[indice] = s;
			nombres[indice] = nombre;
			activos[indice] = true;
		}
		pthread_mutex_unlock(&mutex);

		printf("Se ha conectado el cliente %d, su nombre es: %s\n", indice, nombre);

		Cliente* a = new Cliente;
		a->mundo = this;
		a->indice = indice;
		pthread_t th;
		pthread_create(&th, NULL, hilo_comandos, a);     // hilo con el índice del cliente
	}
}
