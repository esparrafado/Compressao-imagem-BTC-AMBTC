/*********************************************************/
/* Aluno: Lívio Oliveira de Sousa                        */
/* Matricula: 20261045050507                             */
/* Aluno: Gabriel Rodrigues Lemos                        */
/* Matricula: 20261045050132                             */
/* Aluno: Ricardo Hatus Lima Baia                        */
/* Matricula: 20261045050345                             */
/* Aluno: José Eudes Gomes de Moura Júnior               */
/* Matricula: 20261045050183                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao 13.3.0                         */
/*********************************************************/

#ifndef PGM_H
#define PGM_H

struct pgm{
	int tipo;
	int c;
	int r;
	int mv;
	unsigned char *pData;
};

void readPGMImage(struct pgm *, char *);
void viewPGMImage(struct pgm *);
void writePGMImage(struct pgm *, char *);

#endif
