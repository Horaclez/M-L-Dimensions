# Mario & Luigi: Fragmentos Dimensionales (GBA Prototype v1.0)

Prototipo jugable (~10-15 minutos de aventura RPG) inspirado en **Mario & Luigi: Superstar Saga** para **Game Boy Advance** (`mGBA`, `RetroArch`, consola `R36S`).

## Caracteristicas Principales
- **5 Heroes Jugables con Pixel Art 16x32 en 8 Direcciones:** Mario, Luigi, Yoshi, Princesa Peach y Bowser, con sombras en el suelo, animacion de caminata y poses de accion.
- **Exploracion Estilo Superstar Saga (6 Salas Scrolling 512x256 px):**
  - **Nexo Estelar (Base Central):** Maestro Champinon (dialogos y curacion completa HP/BP), bloques `?` y 5 Portales Dimensionales.
  - **Dim 1: Super Mario Bros. (8-Bit):** Pradera clasica con roca agrietada, orbe interruptor y puente energetico.
  - **Dim 2: Super Mario Bros. 3 (Teatro NES):** Foso teatral, muro de hielo y rescate de Bowser.
  - **Dim 3: Super Mario World (16-Bit):** Colinas dinosaurio y rescate de la Princesa Peach.
  - **Dim 4: Yoshi's Island (Crayon Pastel):** Isla pastel y rescate de Yoshi.
  - **Dim 5: Vacio de Vortexia:** Fortaleza final y batalla contra el jefe **Vortexia (32x32)**.
- **Habilidades de Campo en Tiempo Real (`R`) y Progresion Metroidvania:**
  - **Mario (`Martillo`):** Rompe rocas agrietadas.
  - **Luigi (`Pulso de Rayo`):** Activa orbes interruptores cercanos.
  - **Yoshi (`Lenguetazo`):** Activa orbes interruptores a gran distancia.
  - **Peach (`Planeo Sombrilla`):** Manten `[A]` en el aire para planear sobre rios y fosos.
  - **Bowser (`Aliento de Fuego`):** Derrite muros de hielo y rompe rocas.
- **Combate por Turnos con Action Commands:**
  - **Salto Solo (`A` / `B`):** Pulsa justo al caer sobre el enemigo para encadenar un segundo pisotón critico.
  - **10 Ataques Tandem Cooperativos:** Secuencias interactivas de 3 pasos (`A-B-A`, `B-A-B`, etc.) unicas para cada combinacion de duo.
  - **Esquiva y Contraataque en Tiempo Real:** Durante el ataque enemigo, pulsa `[A]` para que salte el Lider y `[B]` para que salte el Companero y contraataquen.
  - **Subida de Nivel con Ruleta Bonus, Objetos e Insignias Equipables.**
- **Musica Chiptune y Efectos PSG de 4 Canales** integrados en hardware GBA.

## Controles
- **Cruceta (8 direcciones):** Mover al duo por el mapa / navegar menus.
- **`A`:** Saltar con el Lider (golpea bloques `?` desde abajo) / Hablar / Abrir cofres / Action Command Lider.
- **`B`:** Saltar con el Companero / Cancelar / Action Command Companero.
- **`R`:** Usar habilidad de campo del Lider activo (Martillo, Rayo, Lengua, Planeo o Fuego).
- **`L`:** Rotar Lider y Duo activo entre los heroes desbloqueados.
- **`START`:** Abrir Menu de Equipo, Objetos (uso y compra) e Insignias *(pulsa `SELECT` dentro de Pausa si deseas desbloquear a los 5 heroes al instante para probar todos los duos)*.
