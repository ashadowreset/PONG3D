#include <SDL.h>
#include <iostream>
#include <stdbool.h>
#include <cmath>
#include <SDL_ttf.h>
#include <string>

using namespace std;

//Menu Principal (Botones)-----------------------------------------------------------------------------------------------------------------------------
enum EstadoJuego
{
    MENU,
    JUGANDO,
    GAMEOVER
};

//CONSTANTES-------------------------------------------------------------------------------------------------------------------------------------------
const int SCREEN_WIDTH = 1920;
const int SCREEN_HEIGHT = 1080;

const int PADDLE1_WIDTH = 120;
const int PADDLE2_WIDTH = 360;

const int PADDLE1_HEIGHT = 10;
const int PADDLE1_SPEED = 8;

const int PADDLE2_HEIGHT = 30;
const int PADDLE2_SPEED = 12;

const float BALL_MIN_SIZE = 10.0f;
const float BALL_MAX_SIZE = 30.0f;
const int BALL_SPEED_X = 7;
const int BALL_SPEED_Y = 7;

//STRUCTS----------------------------------------------------------------------------------------------------------------------------------------------
struct Partida
{
    int scoreJugador1 = 0;
    int scoreJugador2 = 0;
    bool gameOver = false;
};

struct Paleta {
    float x, y;
    float velX;
};

struct Pelota {
    float x, y;
    float velX, velY;
    float size;
    bool colisionando = true;
};

struct Linea
{
    float xInicial, yInicial;
    float xFinal, yFinal;
};

// Declaracion de funciones----------------------------------------------------------------------------------------------------------------------------
bool inicializar(SDL_Window*& window, SDL_Renderer*& renderer);
void procesarInput(bool& running, Paleta& p1, Paleta& p2, EstadoJuego& estado, int& opcionMenu);
void actualizar( Paleta& p1, Paleta& p2, Pelota& pelota, const Linea& diagonal1, const Linea& diagnonal2, Partida& partida);
void renderizar( SDL_Renderer* renderer, const Paleta& p1, const Paleta& p2, const Pelota& pelota, TTF_Font* fuente, const Partida& partida, const Linea& diagonal1, const Linea& diagonal2);
void limpiar(SDL_Window* window, SDL_Renderer* renderer);
bool verificarColision(SDL_FRect rectA, SDL_FRect rectB);
bool colisionLineaDiagonal1(const Pelota& pelota, const Linea& linea1);
bool colisionLineaDiagonal2(const Pelota& pelota, const Linea& linea2);
void dibujarTexto(SDL_Renderer* renderer, TTF_Font* fuente, const string& texto, int x, int y, SDL_Color color);



//INICIALIZAR JUEGO------------------------------------------------------------------------------------------------------------------------------------

bool inicializar(SDL_Window*& window, SDL_Renderer*& renderer) {
	//Inicializar SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        cout << "Error al inicializar SDL: " << SDL_GetError() << endl;
        return false;
    }

	//Inicializar TTF
    if (TTF_Init() == -1)
    {
        cout << "Error SDL_ttf: " << TTF_GetError() << endl;

        return false;
    }

    //Crear ventana
    window = SDL_CreateWindow("Pong3D Juan Carracedo - SDL2", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    
	//Verificar si la ventana se creo correctamente
    if (!window) {
        cout << "Error al crear la ventana: " << SDL_GetError() << endl;
        return false;
    }

    //Crear renderer
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    //Verificar si el renderer se creo correctamente
    if (!renderer) {
        cout << "Error al crear el renderer: " << SDL_GetError() << endl;
        return false;
    }

    return true;
}

void procesarInput(bool& running, Paleta& p1, Paleta& p2, EstadoJuego& estado, int& opcionMenu) {
    SDL_Event evento;
    while (SDL_PollEvent(&evento)) {
        
        //Cierre Ventana PONG--------------------------------------------------------------------------------------------------------------------------
        if (evento.type == SDL_QUIT)
        {
            running = false;
        }
        
        //Sistema Menu Principal-----------------------------------------------------------------------------------------------------------------------
        if (estado == MENU)
        {
            //Input Flecha Abajo
            if (evento.type == SDL_KEYDOWN)
            {
                switch (evento.key.keysym.sym)
                {
                    case SDLK_UP:
                    case SDLK_w:
                        opcionMenu--;
                        break;

                    case SDLK_DOWN:
                    case SDLK_s:
                        opcionMenu++;
                        break;

                    case SDLK_RETURN:

                        if (opcionMenu == 0)
                        {
                            estado = JUGANDO;
                        }
                        //Boton Salir = 1 -> False cierra juego
                        else
                        {
                            running = false;
                        }

                    break;
                }
            }

            //UI Botones-------------------------------------------------------------------------------------------------------------------------------
            if (opcionMenu < 0) {
                opcionMenu = 1;
            }

            if (opcionMenu > 1) {
                opcionMenu = 0;
            }
        }
    }
    if (estado == JUGANDO)
    {
        // Manejo del teclado por estado (más fluido para juegos)
        const Uint8* estadoTeclado = SDL_GetKeyboardState(NULL);

        // Control Jugador 1 (Teclas A y D)
        p1.velX = 0;
        if (estadoTeclado[SDL_SCANCODE_A]) p1.velX = -PADDLE1_SPEED;
        if (estadoTeclado[SDL_SCANCODE_D]) p1.velX = PADDLE1_SPEED;

        // Control Jugador 2 (Flechas Arriba y Abajo)
        p2.velX = 0;
        if (estadoTeclado[SDL_SCANCODE_LEFT]) p2.velX = -PADDLE2_SPEED;
        if (estadoTeclado[SDL_SCANCODE_RIGHT]) p2.velX = PADDLE2_SPEED;
    }
}

//Colisiones entre la pelota y la paleta---------------------------------------------------------------------------------------------------------------
bool verificarColision(SDL_FRect rectA, SDL_FRect rectB)
{
    return (rectA.y < rectB.y + rectB.h &&
        rectA.y + rectA.h > rectB.y &&
        rectA.x < rectB.x + rectB.w &&
        rectA.x + rectA.w > rectB.x);
}

void actualizar(Paleta& p1, Paleta& p2, Pelota& pelota, const Linea& diagonal1, const Linea& diagonal2, Partida& partida) {
    
    // Crear rectangulos para las paletas y la pelota
    SDL_FRect rectP1 = { p1.x, p1.y, (float)PADDLE1_WIDTH, (float)PADDLE1_HEIGHT };
    SDL_FRect rectP2 = { p2.x, p2.y, (float)PADDLE2_WIDTH, (float)PADDLE2_HEIGHT };
    SDL_FRect rectPelota = { pelota.x, pelota.y, pelota.size, pelota.size };
    
    // MOVIMIENTO PALETAS------------------------------------------------------------------------------------------------------------------------------
    
    p1.x += p1.velX;
    p2.x += p2.velX;
    

    // Límites de las paletas (pantalla)---------------------------------------------------------------------------------------------------------------
    //Jugador Arriba
    if (p1.x < (SCREEN_WIDTH / 4)) p1.x = SCREEN_WIDTH / 4;
    if (p1.x + PADDLE1_WIDTH > (SCREEN_WIDTH / 4) * 3) p1.x = ((SCREEN_WIDTH / 4) * 3) - PADDLE1_WIDTH;

    //Jugador Abajo
    if (p2.x < 0) p2.x = 0;
    if (p2.x + PADDLE2_WIDTH > SCREEN_WIDTH) p2.x = SCREEN_WIDTH - PADDLE2_WIDTH;

    
    //MOVIMIENTO PELOTA--------------------------------------------------------------------------------------------------------------------------------
    pelota.x += pelota.velX;
    pelota.y += pelota.velY;

    //La pelota se va agrandando/achicando segun donde este posicionado--------------------------------------------------------------------------------
    float porcentaje = pelota.y / (float)SCREEN_HEIGHT;
    pelota.size = BALL_MIN_SIZE + porcentaje * (BALL_MAX_SIZE - BALL_MIN_SIZE);



    //COLISIONES---------------------------------------------------------------------------------------------------------------------------------------
    // Colisión de la pelota con las lineas diagonales
    if (colisionLineaDiagonal1(pelota, diagonal1) || colisionLineaDiagonal2(pelota, diagonal2)) {
        if (pelota.colisionando)
        {
            pelota.velX = pelota.velX * (-1);
            pelota.colisionando = false;
        }
    }
    else
    {
        pelota.colisionando = true;
    }

    //COLISIONES CON LAS PALETAS-----------------------------------------------------------------------------------------------------------------------
    // Colisión con Paleta 1
    if (verificarColision(rectPelota, rectP1) && pelota.velY < 0)
    {
        float centroPaleta =
            p1.x + PADDLE1_WIDTH / 2.0f;

        float centroPelota =
            pelota.x + pelota.size / 2.0f;

        float distancia =
            centroPelota - centroPaleta;

        float porcentaje =
            distancia / (PADDLE1_WIDTH / 2.0f);

        pelota.velX = porcentaje * 8.0f;

        pelota.velY = fabs(pelota.velY);
    }

    // Colisión con Paleta 2
    if (verificarColision(rectPelota, rectP2) && pelota.velY > 0)
    {
        float centroPaleta =
            p2.x + PADDLE2_WIDTH / 2.0f;

        float centroPelota =
            pelota.x + pelota.size / 2.0f;

        float distancia =
            centroPelota - centroPaleta;

        float porcentaje =
            distancia / (PADDLE2_WIDTH / 2.0f);

        pelota.velX = porcentaje * 8.0f;

        pelota.velY = -fabs(pelota.velY);
    }


    //SISTEMA PUNTAJE----------------------------------------------------------------------------------------------------------------------------------
    // Si la pelota sale de la pantalla (Punto / Reset)
    // La pelota salió por arriba, Punto para el jugador de abajo
    if (pelota.y < 0)
    {
        partida.scoreJugador2++;

        pelota.x = SCREEN_WIDTH / 2 - pelota.size / 2;
        pelota.y = SCREEN_HEIGHT / 2 - pelota.size / 2;

        pelota.velX = BALL_SPEED_X;
        pelota.velY = BALL_SPEED_Y;
    }

    // La pelota salió por abajo, Punto para el jugador de arriba
    if (pelota.y > SCREEN_HEIGHT)
    {
        partida.scoreJugador1++;

        pelota.x = SCREEN_WIDTH / 2 - pelota.size / 2;
        pelota.y = SCREEN_HEIGHT / 2 - pelota.size / 2;

        pelota.velX = BALL_SPEED_X;
        pelota.velY = -BALL_SPEED_Y;
    }

    //GAME OVER----------------------------------------------------------------------------------------------------------------------------------------
    if (partida.scoreJugador1 >= 10)
    {
        partida.gameOver = true;
    }

    if (partida.scoreJugador2 >= 10)
    {
        partida.gameOver = true;
    }

}



//Colision con Lineas diagonales-----------------------------------------------------------------------------------------------------------------------
bool colisionLineaDiagonal1(const Pelota& pelota, const Linea& linea1)
{
    float centroX = pelota.x + pelota.size / 2.0f;
    float centroY = pelota.y + pelota.size / 2.0f;

    float A1 = linea1.yFinal - linea1.yInicial;
    float B1 = linea1.xInicial - linea1.xFinal;
    float C1 = linea1.xFinal * linea1.yInicial - linea1.xInicial * linea1.yFinal;

    float distancia1 = fabs(A1 * centroX + B1 * centroY + C1) / sqrt(A1 * A1 + B1 * B1);

    return distancia1 < pelota.size;
}

bool colisionLineaDiagonal2(const Pelota& pelota, const Linea& linea2)
{
    float centroX = pelota.x + pelota.size / 2.0f;
    float centroY = pelota.y + pelota.size / 2.0f;

    float A2 = linea2.yFinal - linea2.yInicial;
    float B2 = linea2.xInicial - linea2.xFinal;
    float C2 = linea2.xFinal * linea2.yInicial - linea2.xInicial * linea2.yFinal;

    float distancia2 = fabs(A2 * centroX + B2 * centroY + C2) / sqrt(A2 * A2 + B2 * B2);

    return distancia2 < pelota.size;
}

//RENDER MENU------------------------------------------------------------------------------------------------------------------------------------------
void renderizarMenu(SDL_Renderer* renderer, TTF_Font* fuente, TTF_Font* fuenteTitulo, int opcionSeleccionada)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_Color blanco = { 255,255,255,255 };
    SDL_Color amarillo = { 255,255,0,255 };

    dibujarTexto(renderer, fuenteTitulo, "PONG", 585, 100, blanco);

    //FEEDBACK VISUAL BOTON SELECCIONADO---------------------------------------------------------------------------------------------------------------
    dibujarTexto(renderer, fuente, "JUGAR", 850, 450, opcionSeleccionada == 0 ? amarillo : blanco);

    dibujarTexto( renderer, fuente, "SALIR", 860, 550, opcionSeleccionada == 1 ? amarillo : blanco);

    SDL_RenderPresent(renderer);
}

//RENDER (DIBUJO) -------------------------------------------------------------------------------------------------------------------------------------
void renderizar(SDL_Renderer* renderer, const Paleta& p1, const Paleta& p2, const Pelota& pelota, TTF_Font* fuente, const Partida& partida, const Linea& diagonal1, const Linea& diagonal2) {
    
    // Fondo negro
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);


    // Color rojo para jugador 1
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);

    // Dibujar Paleta 1
    SDL_FRect rectP1 = { p1.x, p1.y, (float)PADDLE1_WIDTH, (float)PADDLE1_HEIGHT };
    SDL_RenderFillRectF(renderer, &rectP1);


    //Color azul para jugador 2
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);

    // Dibujar Paleta 2
    SDL_FRect rectP2 = { p2.x, p2.y, (float)PADDLE2_WIDTH, (float)PADDLE2_HEIGHT };
    SDL_RenderFillRectF(renderer, &rectP2);

    
    //Color blanco para el resto de objetos
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    // Dibujar Pelota
    SDL_FRect rectPelota = { pelota.x, pelota.y, pelota.size, pelota.size };
    SDL_RenderFillRectF(renderer, &rectPelota);

    // Dibujar línea diagonal que llega hasta el fondo (largo)
    void DibujarLineasDiagonales(); {
        SDL_RenderDrawLine(
            renderer,
            (int)diagonal1.xInicial,
            (int)diagonal1.yInicial,
            (int)diagonal1.xFinal,
            (int)diagonal1.yFinal
        );

        SDL_RenderDrawLine(
            renderer,
            (int)diagonal2.xInicial,
            (int)diagonal2.yInicial,
            (int)diagonal2.xFinal,
            (int)diagonal2.yFinal
        );
    }

    //ASIGNACION COLORES PARA PUNTAJE JUGADORES--------------------------------------------------------------------------------------------------------
    SDL_Color rojo = { 255, 0, 0, 255 };
    SDL_Color azul = { 0, 0, 255, 255 };
    SDL_Color blanco = { 255, 255, 255, 255 };

    dibujarTexto(renderer, fuente, to_string(partida.scoreJugador1), 100, 100, rojo);

    dibujarTexto(renderer, fuente, to_string(partida.scoreJugador2), 1820, 100, azul);

	//GAME OVER (MOSTRAR TEXTO)------------------------------------------------------------------------------------------------------------------------
    if (partida.gameOver)
    {
        if (partida.scoreJugador1 >= 10)
        {
            dibujarTexto(
                renderer,
                fuente,
                "JUGADOR 1 GANA",
                650,
                500,
                rojo);
        }

        if (partida.scoreJugador2 >= 10)
        {
            dibujarTexto(
                renderer,
                fuente,
                "JUGADOR 2 GANA",
                650,
                500,
                azul);
        }
    }

    
    SDL_RenderPresent(renderer);
}


void dibujarTexto(SDL_Renderer* renderer, TTF_Font* fuente, const string& texto, int x, int y, SDL_Color color)
{
    SDL_Color blanco = { 255,255,255,255 };

    SDL_Surface* surface = TTF_RenderText_Solid(fuente, texto.c_str(), color);

    if (!surface)
        return;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);

    SDL_Rect destino = { x, y, surface->w, surface->h };

    SDL_RenderCopy( renderer, texture, NULL, &destino);

    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

void limpiar(SDL_Window* window, SDL_Renderer* renderer) {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

//FUNCION PRINCIPAL====================================================================================================================================
int main(int argc, char* argv[]) {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    // Inicializar SDL y TTF (Si el programa falla al inicializar, se termina el programa con un código de error -1)
    if (!inicializar(window, renderer)) {
        return -1;
    }

    //Fuentes
    TTF_Font* fuente = TTF_OpenFont("arial.ttf", 72);
    TTF_Font* fuenteTitulo = TTF_OpenFont("FreezerHollow.ttf", 300);
    char* ruta = SDL_GetBasePath();
    cout << "Ruta ejecutable: " << ruta << endl;

    //Menu Principal (Botones)-------------------------------------------------------------------------------------------------------------------------
    EstadoJuego estado = MENU;
    int opcionMenu = 0;

    // Inicialización de los objetos del juego---------------------------------------------------------------------------------------------------------
    Partida partida;
    Paleta jugador1 = { (SCREEN_WIDTH / 2 - 90), 20 - 0, (PADDLE1_WIDTH / 2) };
    Paleta jugador2 = { (SCREEN_WIDTH / 2 - 180), SCREEN_HEIGHT - 40 , PADDLE2_WIDTH / 2 };
    Pelota pelota = { SCREEN_WIDTH / 2 - (15 / 2), SCREEN_HEIGHT / 2 - (15 / 2), BALL_SPEED_X, BALL_SPEED_Y, 15.0f };
    Linea diagonal1 = { SCREEN_WIDTH / 4.0f, 0.0f, 0.0f, (float)SCREEN_HEIGHT };
    Linea diagonal2 = { (SCREEN_WIDTH / 4.0f) * 3.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };

    //GAME LOOP (Ciclo principal del juego)------------------------------------------------------------------------------------------------------------
    bool running = true;
    while (running)
    {
        procesarInput(running, jugador1, jugador2, estado, opcionMenu);

        //MENU MANAGER---------------------------------------------------------------------------------------------------------------------------------
        //PANTALLA MENU PRINCIPAL
        if (estado == MENU)
        {
            renderizarMenu( renderer, fuente, fuenteTitulo, opcionMenu);
        }
        //SELECCIONAR JUGAR
        else if (estado == JUGANDO)
        {
            //GAME OVER
            if (!partida.gameOver)
            {
                actualizar( jugador1, jugador2, pelota, diagonal1, diagonal2, partida);
            }

            renderizar(renderer, jugador1, jugador2, pelota, fuente, partida, diagonal1, diagonal2);
        }

        SDL_Delay(16);
    }

    limpiar(window, renderer);
    return 0;
}