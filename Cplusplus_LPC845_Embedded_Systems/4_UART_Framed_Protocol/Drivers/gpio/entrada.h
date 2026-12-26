/*
 * entrada.h
 *
 *  Created on: 20 may. 2024
 *      Author: chor
 */
/* [ESP] Clase base abstracta para las entradas digitales.
 * [ENG] Abstract base class for digital inputs. */

#ifndef ENTRADA_H_
#define ENTRADA_H_

class entrada {

public:
	entrada();
	virtual bool getValor() const = 0;

};

#endif /* ENTRADA_H_ */
