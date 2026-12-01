#ifndef FILA_H
#define FILA_H

#include <linux/ioctl.h>

#define FILA_MAX 100
#define FILA_MAGIC 'F'

#define FILA_GERAR    _IOR(FILA_MAGIC, 1, int)
#define FILA_CHAMAR   _IOR(FILA_MAGIC, 2, int)
#define FILA_FINALIZAR _IO(FILA_MAGIC, 3)
#define FILA_LIMPAR    _IO(FILA_MAGIC, 4)
#define FILA_TAMANHO  _IOR(FILA_MAGIC, 5, int)

#endif