#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <SDL2/SDL.h>

#define SCREENWIDTH		800.0
#define SCREENHEIGHT	(SCREENWIDTH * 9.0 / 16)
#define WNDPOS			SDL_WINDOWPOS_CENTERED

#define PADDLE1_XPOS	30
#define PADDLE2_XPOS	(SCREENWIDTH - 30)

#define PADDLE_WIDTH	8
#define PADDLE_HEIGHT	50
#define PADDLE_SPEED	300

#define PONG_R			8
#define MAXBOUNCEANGLE	0.8f

typedef struct {
	float		x, y;
} paddle_t;

typedef struct {
	float		x, y;
	float		xvel, yvel;
} pong_t;

typedef struct {
	SDL_Window		*wnd;
	SDL_Renderer	*render;

	bool		quit, gameover;

	paddle_t 	paddles[2];
	pong_t		pong;
} ctInstance_t;

ctInstance_t	cpong;

SDL_Event		e;
SDL_Rect		paddleRect;

float		deltatime;

int			t = 0;

float ballspeed = 300;

void P_DrawPong( void ) {
	int		x, y, d;
	int		cx, cy;

	x = 0;
	y = PONG_R;
	d = 1 - PONG_R;		// decision variable

	cx = cpong.pong.x;
	cy = cpong.pong.y;

	SDL_SetRenderDrawColor(cpong.render, 255, 255, 255, 255);

	while ( x <= y ) {
		SDL_RenderDrawLine(cpong.render, cx - x, cy + y, cx + x, cy + y);
		SDL_RenderDrawLine(cpong.render, cx - x, cy - y, cx + x, cy - y);
		SDL_RenderDrawLine(cpong.render, cx - y, cy + x, cx + y, cy + x);
		SDL_RenderDrawLine(cpong.render, cx - y, cy - x, cx + y, cy - x);

		if ( d < 0 ) {
			d += 2*x + 3;
		} else {
			d += 2 * ( x - y ) + 5;
			y--;
		}

		x++;
	}
}

void IN_Frame( void ) {
	const uint8_t		*keys;

	while ( SDL_PollEvent(&e) ) {
		if ( e.type == SDL_QUIT ) {
			cpong.quit = true;
			return;
		}
	}

	keys = SDL_GetKeyboardState(NULL);

	if ( keys[ SDL_SCANCODE_W ] )
		cpong.paddles[ 0 ].y -= PADDLE_SPEED * deltatime;
	if ( keys[ SDL_SCANCODE_S ] )
		cpong.paddles[ 0 ].y += PADDLE_SPEED * deltatime;
	if ( keys[ SDL_SCANCODE_UP ] )
		cpong.paddles[ 1 ].y -= PADDLE_SPEED * deltatime;
	if ( keys[ SDL_SCANCODE_DOWN ] )
		cpong.paddles[ 1 ].y += PADDLE_SPEED * deltatime;
}

void P_DrawGame( void ) {
	SDL_SetRenderDrawColor(cpong.render, 255, 255, 255, 255);

	for ( int i = 0; i < 2; ++i ) {
		paddleRect.x = cpong.paddles[i].x;
		paddleRect.y = cpong.paddles[i].y;
		paddleRect.w = PADDLE_WIDTH;
		paddleRect.h = PADDLE_HEIGHT;

		SDL_RenderFillRect(cpong.render, &paddleRect );
	}

	P_DrawPong();
}

void P_Step( void ) {
	float		hitfactor, paddlemid;

	// update pong
	cpong.pong.x += cpong.pong.xvel * deltatime;
	cpong.pong.y += cpong.pong.yvel * deltatime;

	// check for collisions
	for ( int i = 0; i < 2; ++i ) {
		if ( cpong.paddles[ i ].y < 0 ) {
			cpong.paddles[ i ].y = 0;
		} else if ( cpong.paddles[ i ].y + paddleRect.h > SCREENHEIGHT ) {
			cpong.paddles[ i ].y = SCREENHEIGHT - paddleRect.h;
		}
	}

	// vertical pong collision
	if ( cpong.pong.y - PONG_R < 0 ) {
		cpong.pong.y = PONG_R;
		cpong.pong.yvel = -cpong.pong.yvel;
	} else if ( cpong.pong.y + PONG_R > SCREENHEIGHT ) {
		cpong.pong.y = SCREENHEIGHT - PONG_R;
		cpong.pong.yvel = -cpong.pong.yvel;
	}

	// horizontal pong collision
	if ( cpong.pong.x - PONG_R < 0 || cpong.pong.x + PONG_R > SCREENWIDTH ) {
		cpong.gameover = true;
		return;
	}

	if ( cpong.pong.x + PONG_R >= cpong.paddles[1].x &&
			cpong.pong.x + PONG_R <= cpong.paddles[1].x + paddleRect.w &&
			cpong.pong.y + PONG_R >= cpong.paddles[1].y &&
			cpong.pong.y - PONG_R <= cpong.paddles[1].y + paddleRect.h ) {
		cpong.pong.x = cpong.paddles[1].x - PONG_R;
		paddlemid = cpong.paddles[1].y + paddleRect.h * 0.5f;
		hitfactor = (cpong.pong.y - paddlemid) / (paddleRect.h * 0.5f);
		cpong.pong.xvel = -ballspeed * cos(hitfactor * MAXBOUNCEANGLE);
		cpong.pong.yvel = ballspeed * sin(hitfactor * MAXBOUNCEANGLE);
		t++;
	} else if ( cpong.pong.x - PONG_R <= cpong.paddles[0].x + paddleRect.w &&
			cpong.pong.x - PONG_R >= cpong.paddles[0].x &&
			cpong.pong.y + PONG_R >= cpong.paddles[0].y &&
			cpong.pong.y - PONG_R <= cpong.paddles[0].y + paddleRect.h ) {
		cpong.pong.x = cpong.paddles[0].x + paddleRect.w + PONG_R;
		paddlemid = cpong.paddles[0].y + paddleRect.h * 0.5f;
		hitfactor = (cpong.pong.y - paddlemid) / (paddleRect.h * 0.5f);
		cpong.pong.xvel = ballspeed * cos(hitfactor * MAXBOUNCEANGLE);
		cpong.pong.yvel = ballspeed * sin(hitfactor * MAXBOUNCEANGLE);
		t++;
	}

	if ( t == 5 ) {
		printf("Speed Increased +50\n");
		ballspeed += 50;
		t = 0;
	}
}

void P_MainLoop( void ) {
	uint64_t	now, lasttime;

	lasttime = SDL_GetPerformanceCounter();

	while ( !cpong.quit ) {
		now = SDL_GetPerformanceCounter();
		deltatime = (float)(now - lasttime) / SDL_GetPerformanceFrequency();
		lasttime = now;

		IN_Frame();
		P_Step();

		SDL_SetRenderDrawColor(cpong.render, 0, 0, 0, 255);
		SDL_RenderClear(cpong.render);

		P_DrawGame();

		SDL_RenderPresent(cpong.render);
	}
}

void P_InitGame( void ) {
	int		paddleY;

	if ( SDL_Init(SDL_INIT_VIDEO) < 0 ) {
		exit(1);
	}

	cpong.wnd = SDL_CreateWindow("cpong", WNDPOS, WNDPOS, SCREENWIDTH, SCREENHEIGHT, 0);
	assert(cpong.wnd != NULL);

	cpong.render = SDL_CreateRenderer(cpong.wnd, -1, SDL_RENDERER_ACCELERATED);
	assert(cpong.render != NULL);

	// init game elements

	paddleY = SCREENHEIGHT / 2;

	cpong.paddles[0].x = PADDLE1_XPOS;
	cpong.paddles[0].y = paddleY;

	cpong.paddles[1].x = PADDLE2_XPOS;
	cpong.paddles[1].y = paddleY;

	cpong.pong.x = SCREENWIDTH / 2;
	cpong.pong.y = paddleY;
	cpong.pong.xvel = ballspeed;
	cpong.pong.yvel = ballspeed;
}

void P_ShutdownGame( void ) {
	SDL_DestroyRenderer(cpong.render);
	SDL_DestroyWindow(cpong.wnd);
	SDL_Quit();
}

int main( int argc, char **argv ) {
	P_InitGame();
	P_MainLoop();
	P_ShutdownGame();

	return 0;
}
