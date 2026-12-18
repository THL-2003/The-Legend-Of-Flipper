# The Legend Of Zelda — remake para Flipper Zero

## Controles
| Botón | Acción |
|---|---|
| Flechas | Mover a Link |
| OK (centro) | **A** – espada (lanza un rayo con la vida llena) |
| OK doble click | **SELECT** – cambiar objeto B |
| Atrás | **B** – usar objeto (bombas / bumerán) |
| Atrás doble click | **START** – pausa, inventario y mapa |
| Atrás mantener | Salir del juego |

## Compilar e instalar
```
pip install ufbt
cd zelda
ufbt            # compila -> dist/zelda_remake.fap
ufbt launch     # con el Flipper conectado por USB: instala y abre
```
O copia `dist/zelda_remake.fap` a `SD/apps/Games/`.

## Recorrido
1. Empiezas en el centro del mundo (mapa 3x3). Entra en la cueva de arriba: el anciano te da la espada.
2. La mazmorra está en la esquina superior derecha.
3. Sala 1 (murciélagos): limpia la sala → llave → abre la puerta de la derecha.
4. Sala de arriba: bumerán. Sala derecha: bombas → pon una bomba junto al muro agrietado de arriba.
5. Derrota al dragón, recoge el contenedor de corazón y la Trifuerza.

Enemigos: Octoroks (disparan rocas; el escudo las bloquea si las miras), Tektites (saltan), Keese (murciélagos), Stalfos (esqueletos) y Aquamentus (jefe).
