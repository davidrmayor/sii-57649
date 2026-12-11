// Mundo.h: interface for the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#pragma once

#if !defined(AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_)
#define AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_

#include <string>
#include <vector>
#include <signal.h>
#include "Plano.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"
#include "Socket.h"

#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>

class CMundoServidor;
struct Cliente { CMundoServidor* mundo; int indice; }; 

class CMundoServidor  
{
public:
	void Init();
	CMundoServidor();
	virtual ~CMundoServidor();	
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	
	void RecibeComandosJugador();

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;
	
	int fd , fd_bot; //fd_sc; de servidor a cliente
	//int fd_cs; de cliente a servidor
	
	Socket servidor;
  	std::vector<Socket> conexiones;
  	std::vector<std::string> nombres;
  	std::vector<bool> activos; 
  	
   	void GestionaConexiones();
   	void RecibeComandosJugador(int indice);
   	
   	pthread_t thid_conexiones;
	pthread_mutex_t mutex;
	
	DatosMemCompartida * dat;
	
	char buffer[1024];
	
	pthread_t thid1;
};

#endif // !defined(AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_)
