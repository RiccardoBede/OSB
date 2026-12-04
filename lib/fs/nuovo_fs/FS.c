#include "../../io.h"
#include "../../io_interrup.h"
#include "../selettore_unita.h"
#include "../io_settore.h" 

//SIZEOF del settore * 4
#define SIZEOF_BLOCCO 4

extern unsigned long long int settori_lba32;
extern unsigned long long int settori_lba48_u;
extern bool lba48_attivo;

static unsigned long long int settore_BITMAP = 0;
static unsigned long long int settore_PARTIZIONE_USO = 0;

typedef enum{
	PARTIZIONE_NORMALE = 0xd0,
	INDIRIZZO_PARTIZIONE = 0xda
}TIPO_PARTIZIONE;


typedef enum{
	INODE_NORMALE = 0xe0
}TIPO_INODE;

typedef struct{
	char nomeFile[16];
	unsigned long long int posizione_relativa_file; //relativa perchè calcolata dalla partizione logica
	unsigned long long int grandezza_blocchi;
}CAMPO_INODE;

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
		if (buffer[contatore_caratteri_buffer] == INODE_NORMALE){	return false;}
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
		buffer[posizione_primo_zero] = INODE_NORMALE;
		scrivi_settore(tipo_disco, settore_PARTIZIONE_USO, buffer, NO_FIRMA);
	}
}

bool aggiungi_inode (DISCO_MONTATO tipo_disco){
	//aggiungere la firma una nuova firma da mettere appena dopo la firma 0xe0 della tabella degli inode per indicare
	//l'inizio del primo campo della tabella, e poi aggiungere tutti i campi del typedef struct
}
