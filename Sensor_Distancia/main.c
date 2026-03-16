/*
 * Sensor_Distancia.c
 */

#define F_CPU 16000000
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>
#include "PinLib/GPIO.h"
#include "LCDLib/LCD.h"

// Declaraciones
void updateDistanceScreen();
void updateCollisionScreen();
void sendPulse();

/* 0 = Medir distancia
 * 1 = Medir colicion
 */
volatile int sensorMode = 0;

/* 0 = Medir en CM
 * 1 = Medir en M
 */
volatile int unit = 0;

float distance = 0.00;

// Mediciones de flanco
volatile uint16_t start = 0;
volatile uint16_t end = 0;
volatile uint16_t pulse = 0;
volatile uint8_t flag = 0;

int main(void){
	// Configurar pines TRIG y ECHO
	DDRD |= (1 << PD7); // TRIG
	DDRB &= (1 << PB0); // ECHO
	
	// Habilitar TIMER 1 como CAPTURA, Calcelar Ruido y Flancos de subida
	TCCR1B |= (1 << ICNC1) | (1 << ICES1) | (1 << CS12) | (0 << CS11) | (1 << CS10);
	TIFR1 = 1 << ICF1;
	TIMSK1 |= (1 << ICIE1);
	
	// Configurar entradas para cambio de modo (PD2 y PD3)
	DDRD &= ~(1 << PD2);
	DDRD &= ~(1 << PD3);
	PORTD |= (1 << PD2) | (1 << PD3); // Activar pull-up

	// Interrupciones externas
	EIMSK |= (1 << INT0) | (1 << INT1); // Habilitar INT0 e INT1
	sei();
	
	// Salida para buzzer
	pinMode('B', 3, OUTPUT);
	
	//Preparar pantalla
	pinMode('B', 7, OUTPUT);
	setPinStatus('B', 7, LOW);
	_delay_ms(20);
	setPinStatus('B', 7, HIGH);
	
	lcd_init();
	lcd_goto_xy(0,0);
	lcd_write_word("Distancia (cm)");
	
	while(1){
		// Realizar medicion
		sendPulse();
		
		// Actualizar distancia en pantalla cada segundo
		_delay_ms(990);
		
		// Calcular distancia
		distance = (pulse * 11) / 10;
		
		// Ajustar rango de distancia a < 2
		if(distance < 2.00){
			distance = 2.00;
		}
		
		// Ajustar rango de distancia a > 50
		if(distance > 50.00){
			distance = 50.00;
		}
		
		if(sensorMode == 0){ // Medir distancia
			updateDistanceScreen();
			
		}else{ // Medir colision
			updateCollisionScreen();
		}
	}
}

// Actualizar distancia en pantalla
void updateDistanceScreen(){
	char stringLength[15];
	
	// Mostrar texto de unidad
	lcd_clear();
	lcd_goto_xy(0,0);
	_delay_ms(10);
	
	if(unit == 0){
		lcd_write_word("Distancia (cm)");
		sprintf(stringLength, "%.2fcm", distance);
	}else{
		float distanceM = distance / 100;
		lcd_write_word("Distancia (m)");
		sprintf(stringLength, "%.2fm", distanceM);
	}
	
	// Mostrar texto de distancia
	lcd_goto_xy(1, 0);
	lcd_write_word(stringLength);
}

// Actualizar medicion de colision
void updateCollisionScreen(){
	// Calcular distancia
	int intDistance = (int)distance;
	
	// Calcular cantidad de #
	int hashes = (16 * (50 - intDistance)) / 48;
	char fillScreen[17];
	
	// Llenar #
	for(int i = 0; i < hashes; i++){
		fillScreen[i] = '#';
	}

	// Llenar el resto con espacios (opcional)
	for(int i = hashes; i < 16; i++){
		fillScreen[i] = ' ';
	}
	fillScreen[17] = '\0';
	
	// Mostrar #
	lcd_clear();
	lcd_goto_xy(0, 0);
	_delay_ms(20);
	lcd_write_word("Medir colision");
	_delay_ms(20);
	lcd_goto_xy(1, 0);
	_delay_ms(20);
	lcd_write_word(fillScreen);
	
	// Sonar Buzzer
	if(intDistance <= 10){
		for(int i = 0; i < 50; i++){
			setPinStatus('B', 3, HIGH);
			_delay_ms(1);
			setPinStatus('B', 3, LOW);
			_delay_ms(1);
		}
	}
}

// Interrupción para INT0 (PD2)
ISR(INT0_vect) {
	sensorMode = 0;
	
	// Cambiar unidad de medida
	if(unit == 0){
		unit = 1;
	}else{
		unit = 0;
	}
}

// Interrupción para INT1 (PD3)
ISR(INT1_vect) {
	sensorMode = 1;
	unit = 1;
}

// Interrupcion para medir tiempo en alto
ISR(TIMER1_CAPT_vect){
	if(flag == 0){
		start = ICR1; // Tiempo de inicio
		TCCR1B &= ~(1<<ICES1); // Cambiar a flanco descendente
		flag = 1;
	}else{
		end = ICR1;  // Tiempo final
		pulse = end - start; // Ancho del pulso
		TCCR1B |= (1<<ICES1); // Regresar flanco ascendente
		flag = 0;
	}
}

// Enviar pulso a TRIGGER
void sendPulse(){
	PORTD &= ~(1 << PD7);
	_delay_us(2);

	PORTD |= (1 << PD7);
	_delay_us(10);

	PORTD &= ~(1 << PD7);
}