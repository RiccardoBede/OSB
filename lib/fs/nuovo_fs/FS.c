#include "../../io.h"
#include "../../io_interrup.h"
#include "../selettore_unita.h"
#include "../io_settore.h" 
#include "FS.h"

//SIZEOF del settore * 4
#define SIZEOF_BLOCCO 4

extern unsigned long long int settori_lba32;
extern unsigned long long int settori_lba48_u;
extern bool lba48_attivo;

static unsigned long long int settore_BITMAP = 0;
static unsigned long long int settore_PARTIZIONE_USO = 100000;

/*typedef enum{
	PARTIZIONE_NORMALE = 0xd0,
	INDIRIZZO_PARTIZIONE = 0xda
}TIPO_PARTIZIONE;


typedef enum{
	FIRMA_INODE = 0xe0,
	ELEMENTO_INODE = 0x1e
}TIPO_INODE;*/

/*typedef struct{
	char nomeFile[16];
	unsigned long long int posizione_relativa_file; //relativa perchè calcolata dalla partizione logica
	unsigned long long int grandezza_blocchi;
}CAMPO_INODE __attribute__((packed));*/

/*	VALUTARE di fare firme a 32/64 bit per evitare che nell'inserimento dei file vengano inseriti dei blob che possano
 *	far scattare le funzioni con dei falsi positivi
 *
 *	[
 *		creare struct inode, con puntatori a cartella e file, size dei file partizione di appartenenza
 *	]
 *
 *	disco_inizializzato () -> bool
 *
 *	crea_bitmap ()
 *		con firma per essere riconosciuto (0xff)
 *		ogni blocco per bit delle word (2 * char)
 *		e tabella indirizzi degli inode
 *		e firma terminazione della bitmap (0xef)
 *
 * 	crea_part (int settore_inizio, int settore_fine)
 * 		con firma per essere riconosciuto (0xd0)
 * 		partizione logica con lista indode per ogni file
 *
 * 	[
 * 		metto l'indirizzo della partizione LOGICA di base dentro alla BITMAP per evitare di salvare nel superblocco della bitmap
 * 		tutti gli indirizzi degli inode ed evitare che la size della bitmap vada a corrompere dei settori contigui che contengono
 * 		degli inode
 * 	]
 *
 * 	crea_inode (struct struttura_inode)
 * 		con firma per essere riconosciuto (0x1f)
 *		lista dei file e cartelle contenute
 * 		e firma terminazione dell'inode (0xf1)
 * 		
 * 	crea_file e crea_cartella (partizione di appartenenza, nome, tipologia_file)
 * 		con firma per tipologia di file o cartella
 * 		per la cartella VALUTARE di fare una struct da mette per fare una tabella con i file di appartenenza
 *
 * 	EVENTUALI 
 *
 * 	formattazione_disco (bool zeri)
 * 		con zeri per formattazione di zeri
 * 		e senza bool con rimozione o ripristino della bitmap con tutti 0 per bit
 *
 *
 */


//prototipi
void ripara_fs();
bool disco_inizializzato();
void crea_BITMAP (DISCO_MONTATO);

//inserire la funzione appena dopo tipo_unita_montata() per passare il DISCO_MONTATO
void INIT_fs (DISCO_MONTATO tipo_disco){
	print("\nINIT FS", VGA_TEXT_BIANCO_NERO);
	unsigned long long int cerca_bitmap = 1;
	unsigned char firma_bitmap[2];
	
	if (SETTORE_BITMAP != 0){	return;}

	while (((cerca_bitmap < settori_lba32) && !lba48_attivo) || ((cerca_bitmap < settori_lba48_u) && lba48_attivo)){
		leggi_settore(tipo_disco, cerca_bitmap, firma_bitmap, sizeof(firma_bitmap));
		if ((firma_bitmap[0] == firma_bitmap[1]) && firma_bitmap[0] == 0xff){ //accorciare il tempo di attesa perchè se esp1 è falsa in and non vengono controllati gli altri esp 
			settore_BITMAP = cerca_bitmap;
			return;
		}
	}
	
	SelezioneComando bitmap_non_trovata[] = {{"Ripara filesystem", VGA_TEXT_VERDE_NERO}, {"Ricrea BITMAP (FORMATTAZIONE DISCO)!", VGA_TEXT_ROSSO_CHIARO_ROSSO}, {"Esci", VGA_TEXT_GIALLO_NERO}};
	switch (multiInput("Superblocco BITMAP non trovato!", bitmap_non_trovata, (sizeof(bitmap_non_trovata) / sizeof(bitmap_non_trovata[0])), VGA_TEXT_BIANCO_NERO)){
		case 0:
			clear();
			print("RIPARAZIONE FILESYSTEM\n", VGA_TEXT_VERDE_NERO);
			ripara_fs();
			break;
		case 1:
			clear();
			print("INIZIALIZZAZIONE DISCO\n", VGA_TEXT_GIALLO_NERO);
			crea_bitmap(tipo_disco);
			break;
		case 2:
			print("NUSSUNA OPZIONE E\' STATA ESEGUITA!\n", VGA_TEXT_GIALLO_NERO);
			break;
		default:
			print("NUSSUNA OPZIONE E\' STATA ESEGUITA!\n", VGA_TEXT_GIALLO_NERO);
			break;
	}
	return;
}


void crea_bitmap (DISCO_MONTATO tipo_disco){
	unsigned long long int blocchi_totali = 0;
	
	/*Per mettere bit a bit da sinistra a destra dentro ad un char devo fare
	 *uno shift bit a bit << e la formula è 0x80 che è l'ottavo bit del char 
	 *e per aggiungere il bit prima quindi quello contiguo più a destra
	 *		devo fare 0x80 + (0x80 / 2)
	 *
	 *L'unico accorgimemto è per 0xff quindi char saturo e a quel punto 
	 *devo fare 0x80 * 2 + (0x80 * 2 / 2)
	 *
	 *Dimensione massima accetta da lba48 è 2tb quidi 2 000 000 000 000
	 *2 tb -> 2 000 000 000 000 * 2 -> settore (512 byte) -> 4 000 000 000 000
	 *
	 * settore (512 byte) / 4 -> 1 000 000 000 000 bit,
	 * quidi la dimensione massima è di circa 125 MB
	 *
	 *quindi o faccio un array di char con 64 bit quindi 8 oppure multiplo per
	 *fare tutto in meno accessi al disco possibili
	 *
	 *quindi o si fa un accesso unico altrimenti ciclata con while oppure
	 *ciclo di azzeramento bit dell'array e unica scrittura*/
	
	print("CREAZIONE BITMAP\n", VGA_TEXT_BIANCO_NERO);
	
	if(!lba48_attivo){
		blocchi_totali = (settori_lba32 / SIZEOF_BLOCCO);
	}else{
		blocchi_totali = (settori_lba48_u / SIZEOF_BLOCCO);
	}
	
	printint(blocchi_totali, VGA_TEXT_BIANCO_NERO);
	
	TIPO_SETTORE firma = SETTORE_BITMAP;
	char blocchi[512];
	unsigned short int carattere_blocchi = 0;
	while (carattere_blocchi < sizeof(blocchi)){	
		blocchi[carattere_blocchi] = 0x00;
		carattere_blocchi++;
	}

	settore_BITMAP = 1;
	while (1){	
		if (settore_BITMAP != 1){
			firma = NO_FIRMA;
		}
		//grandezza totale di scritture dei blocchi è maggiore di ciò che mi rimane da mappare
		if ((sizeof(blocchi) * 8) > blocchi_totali){
			blocchi[((sizeof(blocchi) * 8) - ((sizeof(blocchi) * 8) - blocchi_totali)) / 8] = 0xfb;
			blocchi[((sizeof(blocchi) * 8) - ((sizeof(blocchi) * 8) - blocchi_totali)) / 8 + 1] = 0xfb;
			blocchi[((sizeof(blocchi) * 8) - ((sizeof(blocchi) * 8) - blocchi_totali)) / 8 + 2] = '\0';
			scrivi_settore(tipo_disco, settore_BITMAP, blocchi, firma);
			break;
		}
		scrivi_settore(tipo_disco, settore_BITMAP, blocchi, firma);
		
		blocchi_totali -= sizeof(blocchi) * 8;
		settore_BITMAP++;
	}
}

void crea_partizione (DISCO_MONTATO tipo_disco, unsigned long long int settore_inizio, unsigned long long int settore_fine, TIPO_PARTIZIONE tipo_partizione){
	char firma_partizione[32];
	char numero_settore[32];
	unsigned short contatore_carattere_settore = 0;
	
	firma_partizione[0] = tipo_partizione;
	firma_partizione[1] = tipo_partizione;
	unsigned_int_to_stringa(settore_fine, numero_settore, sizeof(numero_settore));

	for (contatore_carattere_settore = 0; contatore_carattere_settore < sizeof(numero_settore) && numero_settore[contatore_carattere_settore] != '\0'; contatore_carattere_settore++){
		firma_partizione[contatore_carattere_settore+2] = numero_settore[contatore_carattere_settore];
	}
	firma_partizione[contatore_carattere_settore+2] = '\0';

	scrivi_settore(tipo_disco, settore_inizio, firma_partizione, NO_FIRMA);

	contatore_carattere_settore = 2;
	while (contatore_carattere_settore < sizeof(firma_partizione)){
		firma_partizione[contatore_carattere_settore] = 0x00;
		numero_settore[contatore_carattere_settore-2] = 0x00;
		contatore_carattere_settore++;
	}
	
	unsigned_int_to_stringa(settore_inizio, numero_settore, sizeof(numero_settore));
	for (contatore_carattere_settore = 0; contatore_carattere_settore < sizeof(numero_settore) && numero_settore[contatore_carattere_settore] != '\0'; contatore_carattere_settore++){
		firma_partizione[contatore_carattere_settore+2] = numero_settore[contatore_carattere_settore];
	}
	firma_partizione[contatore_carattere_settore+2] = '\0';

	scrivi_settore(tipo_disco, settore_fine, firma_partizione, NO_FIRMA);

	//scrivere la partizione dentro al superblocco bitmap
	//devo trovare la dimensione della bitmap (settori_tot / SIZEOF_BLOCCO) poi leggo il settore
	//se è tutto pieno vado a quello dopo o comunque metto che scriva un settore in più la bitmap
	//e poi metto il numero della partizione logica
	
	unsigned char buffer[1024];
	unsigned short int contatore_caratteri_buffer = 0;
	unsigned short int contatore_zeri_buffer = 0;
	unsigned short int posizione_primo_zero = 0;
	leggi_settore(tipo_disco, settore_BITMAP, buffer, sizeof(buffer));

	//verifica che l'intero settore sia vuoto
	//ma non mi interessa perchè se sono sicuro che settore_BITMAP sia vuoto alla fine
	//devo solo vedere se ci sta il numero della partizione e la firma
	/*while (contatore_caratteri_buffer < sizeof(buffer)){
		if (buffer[contatore_caratteri_buffer] == 0x00){
			contatore_zeri_buffer++;
		}
		contatore_caratteri_buffer++;
	}*/

	while (contatore_caratteri_buffer < sizeof(buffer)){
		if (buffer[contatore_caratteri_buffer] == 0x00){
			if (contatore_zeri_buffer == 0){	posizione_primo_zero = contatore_caratteri_buffer;}	
			contatore_zeri_buffer++;
		}else{
			contatore_zeri_buffer = 0;
		}
		contatore_caratteri_buffer++;
	}

	if (contatore_zeri_buffer > sizeof(numero_settore)){
		buffer[posizione_primo_zero] = INDIRIZZO_PARTIZIONE;

		unsigned_int_to_stringa(settore_inizio, numero_settore, sizeof(numero_settore));

		for (contatore_carattere_settore = 0; contatore_carattere_settore < sizeof(numero_settore) && numero_settore[contatore_carattere_settore] != '\0'; contatore_carattere_settore++){
			buffer[contatore_carattere_settore + posizione_primo_zero + 1] = numero_settore[contatore_carattere_settore];
		}
		//buffer[contatore_carattere_settore + posizione_primo_zero + 1] = '\0';

		scrivi_settore(tipo_disco, settore_BITMAP, buffer, NO_FIRMA);
		return;
	}
	//si potrebbe mettere anche una verifica che il blocco successivo sia vuoto e nel caso si amplia la BITMAP
	print("IMPOSSIBILE CREARE PARTIZIONE SUPERBLOCCO BITMAP PIENO!", VGA_TEXT_ROSSO_CHIARO_ROSSO);
	return;
}

//bool perchè faccio la verifica nel while che non ci sia già la firma dell'inode altrienti perdo i file
bool crea_tabella_inode (DISCO_MONTATO tipo_disco){
	unsigned char buffer[1024];
	unsigned short int contatore_caratteri_buffer = 0;
	unsigned short int contatore_zeri_buffer = 0;
	unsigned short int posizione_primo_zero = 0;

	leggi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, sizeof(buffer));
	
	while (contatore_caratteri_buffer < sizeof(buffer)){
		if (buffer[contatore_caratteri_buffer] == FIRMA_INODE){	return false;}
		if (buffer[contatore_caratteri_buffer] == 0x00){
			if (contatore_zeri_buffer == 0){	posizione_primo_zero = contatore_caratteri_buffer;}	
			contatore_zeri_buffer++;
		}else{
			contatore_zeri_buffer = 0;
		}
		contatore_caratteri_buffer++;
	}

	//vedere se aggiungere la condizione per verificare che la partizione sia abbastanza grande da tenere i file
	//che semplicemente si fa prendendo la grandezza dopo la firma della partizione e di quella
	//fai settore_PARTIZIONE_USO - il numero ricavato e vedi se fare la tabella degli inode o meno
	if (true){
		buffer[posizione_primo_zero] = FIRMA_INODE;
		scrivi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, NO_FIRMA);
	}
}

//restituisce il primo blocco libero all'interno della partizione in uso
//di conseguenza i prossimi 4 settori = 1 blocco sono liberi
//
//tenere in considerazione di aggiungere +1 a settore_PARTIZIONE_USO per tenere 
//libero un settore in più per la tabella degli inode
unsigned long long int blocco_libero (DISCO_MONTATO tipo_disco){
	unsigned char buffer[1024];
	unsigned char indirizzo_fine_partizione[32];
	unsigned short int contatore_indirizzo_partizione_buffer = 0;
	unsigned short int contatore_indirizzo_partizione = 0;
	leggi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, sizeof(buffer));

	//doppia firma quindi prima char_in_stringa() trova la prima e poi +1 verifico che ci sia anche la seconda
	if (buffer[char_in_stringa(PARTIZIONE_NORMALE, buffer) + 1] == PARTIZIONE_NORMALE){
		contatore_indirizzo_partizione_buffer = (char_in_stringa(PARTIZIONE_NORMALE, buffer) + 1);
		while(buffer[contatore_indirizzo_partizione_buffer] != FIRMA_INODE){
			indirizzo_fine_partizione[contatore_indirizzo_partizione] = buffer[contatore_indirizzo_partizione_buffer];
			contatore_indirizzo_partizione++;
			contatore_indirizzo_partizione_buffer++;
		}
	}
	unsigned long long int indirizzo_fine_partizione_int = stringa_to_int(indirizzo_fine_partizione);
	
	unsigned short blocchi_vuoti = 0;
	unsigned long long int blocco_corrente = settore_PARTIZIONE_USO;
	unsigned short int char_vuoti = 0;
	unsigned long long int primo_blocco_vuoto = blocco_corrente;

	//riutilizzo buffer per controllare che il settore sia vuoto
	while (contatore_indirizzo_partizione_buffer < sizeof(buffer)){	
		buffer[contatore_indirizzo_partizione_buffer] = 0x00;
		contatore_indirizzo_partizione_buffer++;
	}
	
	while (blocchi_vuoti <= 4){
		leggi_settore(tipo_disco, blocco_corrente, buffer, sizeof(buffer));
		while (buffer[char_vuoti] < sizeof(buffer)){
			if (char_vuoti == sizeof(buffer)){
				blocchi_vuoti++;
				blocco_corrente++;
				break;
			}
			if (buffer[char_vuoti] == 0x00){
				char_vuoti++;
			}
			else{	
				blocco_corrente++;
				primo_blocco_vuoto = blocco_corrente;
				break;
			}

		}
		if (blocco_corrente > indirizzo_fine_partizione_int){
			print("IMPOSSIBILE TROVARE BLOCCO LIBERO, PARTIZIONE PIENA!", VGA_TEXT_ROSSO_CHIARO_ROSSO);
			return 0;
		}
	}
	return primo_blocco_vuoto; 
}

bool aggiungi_inode (DISCO_MONTATO tipo_disco, CAMPO_INODE campo_inode){
	//aggiungere la firma una nuova firma da mettere appena dopo la firma 0xe0 della tabella degli inode per indicare
	//l'inizio del primo campo della tabella, e poi aggiungere tutti i campi del typedef struct
	
	unsigned char buffer[1024];
	unsigned short int contatore_caratteri_buffer = 0;
	unsigned short int contatore_zeri_buffer = 0;
	unsigned short int posizione_primo_zero = 0;
	
	leggi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, sizeof(buffer));

	while (contatore_caratteri_buffer < sizeof(buffer)){
		if (buffer[contatore_caratteri_buffer] == 0x00){
			if (contatore_zeri_buffer == 0){	posizione_primo_zero = contatore_caratteri_buffer;}	
			contatore_zeri_buffer++;
		}else{
			contatore_zeri_buffer = 0;
		}
		contatore_caratteri_buffer++;
	}
	
	//faccio la somma di sizeof dell typedef di CAMPO_INODE perchè non ho abilitato in gcc il falg degli __attribute__
	if (contatore_zeri_buffer >= (sizeof(campo_inode.nomeFile) + sizeof(campo_inode.posizione_relativa_file) + sizeof(campo_inode.grandezza_blocchi))){
		unsigned short contatore_caratteri_inode = 0;
		buffer[posizione_primo_zero] = ELEMENTO_INODE;

		//nomeFile
		for (contatore_caratteri_inode = 0; contatore_caratteri_inode < sizeof(campo_inode.nomeFile) && campo_inode.nomeFile[contatore_caratteri_inode] != '\0'; contatore_caratteri_inode++){
			buffer[posizione_primo_zero + contatore_caratteri_inode + 1] = campo_inode.nomeFile[contatore_caratteri_inode];
		}
		
		buffer[posizione_primo_zero + (contatore_caratteri_inode++) + 1] = SEPARATORE_ELEMENTO_INODE;

		//posizione_relativa_file
		unsigned char posizione_relativa[32];
		unsigned short contatore_posizione_relativa = 0;

		unsigned long long int blocco_libero_file = blocco_libero(tipo_disco);
		if (blocco_libero_file == 0){
			print("IMPOSSIBILE INSERIRE CAMPO INODE NELLA PARTIZIONE!", VGA_TEXT_ROSSO_CHIARO_ROSSO);
			return false;
		}
		unsigned_int_to_stringa((settore_PARTIZIONE_USO + (blocco_libero_file - settore_PARTIZIONE_USO)), posizione_relativa, sizeof(posizione_relativa));

		for (contatore_caratteri_inode; contatore_caratteri_inode < sizeof(buffer) && posizione_relativa[contatore_posizione_relativa] != '\0'; contatore_caratteri_inode++){
			buffer[posizione_primo_zero + contatore_caratteri_inode + 1] = posizione_relativa[contatore_posizione_relativa];
			contatore_posizione_relativa++;
		}

		//grandezza_blocchi (per adesso non funziona)
		unsigned char grandezza_blocchi[1];
		unsigned short contatore_grandezza_blocchi = 0;
		unsigned_int_to_stringa(SIZEOF_BLOCCO, grandezza_blocchi, sizeof(grandezza_blocchi));

		for (contatore_caratteri_inode; contatore_caratteri_inode < sizeof(buffer) && grandezza_blocchi[contatore_grandezza_blocchi] != '\0'; contatore_caratteri_inode++){
			buffer[posizione_primo_zero + contatore_caratteri_inode + 1] = grandezza_blocchi[contatore_grandezza_blocchi];
			contatore_grandezza_blocchi++;
		}
		buffer[posizione_primo_zero + contatore_caratteri_inode + 1] = '\0';
		scrivi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, NO_FIRMA);
		printint(settore_PARTIZIONE_USO, VGA_TEXT_BIANCO_NERO);
		return true;
	}
	
	print("IMPOSSIBILE INSERIRE CAMPO INODE NELLA PARTIZIONE!", VGA_TEXT_ROSSO_CHIARO_ROSSO);
	return false;
}
