function [x_par, x_impar] = f_get_even_odd(n, x)
%[ESP] Declaración de la función, recibe vector de índices y señal.
%[ENG] Function declaration, receives index vector and signal.

% Author: Facundo Costarelli

% [ESP] f_get_even_odd(n, x) descompone la señal x en su parte par e impar.
%
% Variables de entrada:
% n %Vector de indices de la señal de entrada, debe ser simetrico
% x %Señal a descomponer (discreta)
%
% Variables de salida:
% x_par %Parte par de x(n)
% x_impar %Parte impar de x(n)
%
% Ejemplo:
% n = -10 : 10;
% x = n + 1; %Donde n es la parte impar, y 1 es la par
% [x_par, x_impar] = f_get_even_odd(n, x);
% x_new = x_par + x_impar;
%
% figure;
% subplot(411); stem(n, x); ylabel('x');
% subplot(412); stem(n, x_par); ylabel('x\_par');
% subplot(413); stem(n, x_impar); ylabel('x\_impar');
% subplot(414); stem(n, x_new); ylabel('x\_new');
% [ENG] f_get_even_odd(n, x) splits the signal x into its even and odd parts.
% Input variables:
% n %Index vector of the input signal, must be symmetric
% x %Signal to split (discrete)
% Output variables:
% x_par %Even part of x(n)
% x_impar %Odd part of x(n)
% The example above uses x = n + 1, where n is the odd part and 1 the even part

% [ESP] Para la obtención de la parte par e impar utilizo las expresiones
% propuestas en el capítulo 1 pagina 27 del libro de Asys. Esto es:
% x_par = 0.5 * (x[n] + x[-n])
% x_impar = 0.5 * (x[n] - x[-n])
% [ENG] To get the even and odd parts, the expressions from
% chapter 1, page 27 of the Asys book are used:
% x_par = 0.5 * (x[n] + x[-n])
% x_impar = 0.5 * (x[n] - x[-n])
%

%[ESP] Cálculo de la componente par usando la fórmula.
%[ENG] Calculating the even component using the formula.
% Señal par obtenida
x_par = 0.5 * (x + fliplr(x));

%[ESP] Cálculo de la componente impar usando la fórmula.
%[ENG] Calculating the odd component using the formula.
% Señal impar obtenida
x_impar = 0.5 * (x - fliplr(x));

end
%[ESP] Fin de la función.
%[ENG] End of the function.

