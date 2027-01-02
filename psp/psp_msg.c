#include "psp.h"

extern int os9x_language;

const char *s9xTYL_msg_ml[MSG_TOTAL_LANG][MSG_TOTAL_ENTRIES] = {
	[MSG_EN] = {
	//pt-BR (ASCII-safe default)
		//error
		[ERR_OUT_OF_MEM] = "Memoria insuficiente",
		[ERR_READ_MEMSTICK] = "Erro ao ler Memory Stick.\nVerifique o cartao em um PC, pode estar corrompido.",

		[ERR_INIT_SNES] = "Falha ao iniciar SNES, erro de memoria",
		[ERR_LOADING_ROM] = "Erro ao carregar ROM",
		[ERR_INIT_GFX] = "Falha ao iniciar graficos",

		[ERR_CANNOT_ALLOC_MEM] = "Nao foi possivel alocar memoria",

		[ERR_USB_STARTING_USBBUS] = "Erro ao iniciar driver USB Bus (0x%08X)\n",
		[ERR_USB_STARTING_USBMASS] = "Erro ao iniciar driver USB Mass Storage (0x%08X)\n",
		[ERR_USB_SETTING_CAPACITY] = "Erro ao definir capacidade USB Mass Storage (0x%08X)\n",
		//confirm
		[ASK_EXIT] = "Sair do ShadowSneS ?",
		[ASK_DELETE] = "Apagar arquivo ?",
		[ASK_SAVEDIR] = "Pasta de saves nao encontrada.\n"
			"Para criar na pasta do emulador, aperte " SJIS_CIRCLE  "\n"
			"Para criar em SAVEDATA, aperte " SJIS_CROSS "\n",
		//info
		[INFO_USB_ON] = "USB ativado",
		[INFO_USB_OFF] = "USB desativado",
		[INFO_DELETING] = "Apagando...",
		[INFO_EXITING] = "Saindo, aguarde...",
		//filer
		[FILER_STATUS_CANEXIT1] = "%s ABRIR " SJIS_SQUARE " ABRIR padrao " SJIS_STAR " %s VOLTAR "  SJIS_STAR " " SJIS_TRIANGLE " %s "  SJIS_STAR " PAD NAVEGAR",
		[FILER_STATUS_NOEXIT1] = "%s ABRIR " SJIS_SQUARE " ABRIR padrao  "  SJIS_STAR "  " SJIS_TRIANGLE " %s  " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT ", navegar",
		[FILER_STATUS_CANEXIT2] = "%s ABRIR %s VOLTAR AO JOGO " SJIS_TRIANGLE " %s  " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT ", navegar",
		[FILER_STATUS_NOEXIT2] = "%s ABRIR " SJIS_TRIANGLE " %s                  " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT ", navegar",

		[FILER_STATUS_PARDIR] = "Pasta acima",

		[FILER_TITLE] = "[" EMUNAME_VERSION "] - Escolha um arquivo",

		[FILER_HELP_WINDOW1] = "Aperte START para alternar entre",
		[FILER_HELP_WINDOW2] = "modo NORMAL e NETPLAY.",
#ifdef FW3X
		[FILER_HELP_WINDOW3] = " ",
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW4] = "Aperte HOME para sair.",
#else
		[FILER_HELP_WINDOW4] = "Aperte L+R para sair.",
#endif
#else
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW3] = "Aperte HOME para sair.",
#else
		[FILER_HELP_WINDOW3] = "Aperte L+R para sair.",
#endif
		[FILER_HELP_WINDOW4] = "Aperte R para ligar/desl. USB.",
#endif


		[FILER_HELP_WINDOW5] = "Aperte SELECT para apagar.",

		[FILE_IPS_APPLYING] = "Patch IPS encontrado : %s\nTamanho : %dKo\nAplicando ....",
		[FILE_IPS_PATCHSUCCESS] = "Patch IPS aplicado com sucesso",

		[MENU_STATUS_GENERIC_MSG1] = "Aperte %s para voltar",
		[MENU_STATUS_GENERIC_NEEDRELOAD] = "Pode exigir RECARREGAR para aplicar",
		[MENU_STATUS_GENERIC_NEEDRESET] = "Pode exigir REINICIAR para aplicar",
		[MENU_STATUS_GENERIC_CHANGEMUSIC] = "SELECT muda musica",

		[MENU_TITLE_GENERIC_BAT] = "Bat.",
		[MENU_TITLE_GENERIC_BAT_TIME] = "(%02dh%02dm)",
		[MENU_TITLE_GENERIC_BAT_TEMP] = " Tmp.%d℃",
		[MENU_TITLE_GENERIC_BAT_PLG] = "Tom.",
		[MENU_TITLE_GENERIC_BAT_CHRG] = "Carg.",
		[MENU_TITLE_GENERIC_BAT_LOW] = "Baixa!",

		[MENU_CHANGE_VALUE] = "  ,   mudar valor",
		[MENU_CHANGE_VALUE_WITH_FAST] = "  ,   mudar valor -  ,  rap.",
		[MENU_CANCEL_VALIDATE] = "  ,   cancelar -      confirm.",
		[MENU_DEFAULT_VALUE] = "   valor padrao",
		[MENU_YES] = "sim",
		[MENU_NO] = "nao",
		[MENU_NOT_IMPLEMENTED] = "Ainda nao implementado.\n\n",

		[MENU_SOUND_MODE_NOTEMUL] = "nao emulado",
		[MENU_SOUND_MODE_EMULOFF] = "emulado, sem saida",
		[MENU_SOUND_MODE_EMULON] = "emulado, com saida",

		[MENU_STATE_CHOOSEDEL] = "Escolha slot para APAGAR",
		[MENU_STATE_CHOOSELOAD] = "Escolha slot para ABRIR",
		[MENU_STATE_CHOOSESAVE] = "Escolha slot para SALVAR",
		[MENU_STATE_FREESLOT] = "LIVRE",
		[MENU_STATE_SCANNING] = "Verificando slots usados...",


		[ERR_INIT_OSK] = "falha ao iniciar OSK",
		[ERR_ADD_CODE] = "Limite de codigos cheat atingido!",

		[MENU_CHEATS_ENTERGF] = "Digite codigo GoldFinger",
		[MENU_CHEATS_ENTERPAR] = "Digite codigo Pro Action Replay",
		[MENU_CHEATS_ENTERGG] = "Digite codigo Game Genie",
		[MENU_CHEATS_ENTERRAW] = "Digite codigo RAW\nFormato: ENDERECO - NOVO VALOR",
		[MENU_CHEATS_CONFIRMREMALL] = "Remover todos os codigos ?",
		[MENU_CHEATS_ENTERNAME] = "Digite o nome",
		[MENU_CHEATS_PREVPAGE] = "L - Pag. ant.",
		[MENU_CHEATS_NEXTPAGE] = "R - Prox. pag.",

		[MENU_STATE_CONFIRMLOAD] = "Progresso atual sera perdido.\nContinuar ?",
		[MENU_STATE_CONFIRMDELETE] = "Apagar este savestate ?",
		[MENU_STATE_CONFIRMSAVE] = "Sobrescrever este savestate ?",
		[MENU_STATE_ISLOADING] = "Carregando state...",
		[MENU_STATE_ISSAVING] = "Salvando state...",
		[MENU_STATE_ISDELETING] = "Apagando...",
		[MENU_STATE_ISIMPORTING] = "Importando state...",
		[MENU_STATE_ISEXPORTINGS9X] = "Exportando state SNES9X...",
		[MENU_STATE_NOSTATE] = "Nenhum state disponivel...",
		[MENU_STATE_AUTOSAVETIMER] = "a cada %dmin.",
		[MENU_STATE_AUTOSAVETIMER_OFF] = "desl.",
		[MENU_STATE_WARNING_LOWBAT] = "Bateria baixa.\nSe o PSP desligar ao salvar, o Memory Stick pode corromper.\nContinuar?",
		[MENU_GAME_SAVINGDEFAULTSETTINGS] = "Salvando config. atual como perfil padrao",
		[MENU_GAME_CONFIRMRESET] = "Reiniciar SNES ?",
		[MENU_MISC_SAVINGJPEG] = "Salvando captura JPEG...",

		[MENU_MISC_BGMUSIC_RAND] = "Aleatorio",
		[MENU_MISC_BGMUSIC_ORDER] = "Em ordem",

		[MENU_MISC_BGMUSIC_UNKNOWN] = "desconhecido",
		[MENU_MISC_BGMUSIC_GAMETITLE] = "Tocando : ",
		[MENU_MISC_BGMUSIC_TITLE] = "Titulo : ",
		[MENU_MISC_BGMUSIC_AUTHOR] = "Autor : ",


		// GAME
		[MENU_ICONS_GAME] = "JOGO",
		[MENU_ICONS_GAME_RESET] = "Reiniciar SNES",
		[MENU_ICONS_GAME_NEW] = "Abrir outro jogo",
		[MENU_ICONS_GAME_DEFAULTSETTINGS] = "Definir como PADRAO",
		[MENU_ICONS_GAME_DEFAULTSETTINGS_HELP] = "Usa as config. atuais como\npadrao para ROMs sem perfil\nproprio salvo.",
		[MENU_ICONS_GAME_EXIT] = "Sair do ShadowSneS",
		// LOAD/SAVE
		[MENU_ICONS_LOADSAVE] = "SALVAR/ABRIR",
		[MENU_ICONS_LOADSAVE_LOADSTATE] = "Carregar state",
		[MENU_ICONS_LOADSAVE_LOADSTATE_HELP] = "Carrega um state salvo.\nSavestate e uma captura\ncompleta do estado do SNES.",
		[MENU_ICONS_LOADSAVE_SAVESTATE] = "Salvar state",
		[MENU_ICONS_LOADSAVE_SAVESTATE_HELP] = "Salva o estado atual",
		[MENU_ICONS_LOADSAVE_DELETESTATE] = "Apagar state",
		[MENU_ICONS_LOADSAVE_DELETESTATE_HELP] = "Apaga um state salvo",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE] = "Importar state",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE_HELP] = "Importa state de versao\nanterior ou do uosnes9x.",

		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE] = "Exportar state SNES9X",
		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE_HELP] = "Exporta state no formato\nSNES9X.",

		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER] = "Auto-savestate timer",
		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER_HELP] = "Salva um state automatico\nperiodicamente.",
		[MENU_ICONS_LOADSAVE_AUTOSRAM] = "Auto-salvar SRAM",
		[MENU_ICONS_LOADSAVE_AUTOSRAM_HELP] = "Salva a SRAM apos cada\nalteracao no jogo.",
		// CONTROLS
		[MENU_ICONS_CONTROLS] = "CONTROLES",
		[MENU_ICONS_CONTROLS_REDEFINE] = "Redefinir",
		[MENU_ICONS_CONTROLS_REDEFINE_HELP] = "Redefine o mapeamento dos\nbotoes.",
		[MENU_ICONS_CONTROLS_INPUT] = "Entrada emulada",
		[MENU_ICONS_CONTROLS_INPUT_HELP] = "Escolhe o controle SNES\nativo.",

		[MENU_CONTROLS_INPUT] = "Controle #%d",
		[MENU_CONTROLS_INPUT_PRESS] = "Aperte um botao para %s",
		[MENU_CONTROLS_INPUT_NOFORMENU] = "Nenhum botao definido para o MENU!\nEscolha um agora",
#ifdef HOME_HOOK
		[MENU_CONTROLS_INPUT_DEFAULT] = "Escolha um perfil padrao : \n\n"
			SJIS_CROSS " - Padrao, SNES no d-pad do PSP.\n\n"
			SJIS_CIRCLE " - Padrao, SNES no analogico do PSP.\n\n"
			SJIS_SQUARE " - Padrao, SNES no d-pad e analogico.\n\n"
			SJIS_TRIANGLE " Cancelar\n",
#else
		[MENU_CONTROLS_INPUT_DEFAULT] = "Escolha um perfil padrao : \n\n"
			SJIS_CROSS " - Padrao, SNES no d-pad. Menu no analog. esq.\n\n"
			SJIS_CIRCLE " - Padrao, SNES no analog. Menu no d-pad esq.\n\n"
			SJIS_SQUARE " - Padrao, d-pad+analog. Menu em LTrg+RTrg.\n\n"
			SJIS_TRIANGLE " Cancelar\n",
#endif

		[MENU_STATUS_CONTROLS_INPUT] = "%s Detectar " SJIS_STAR " %s Menu ",
		[MENU_STATUS_CONTROLS_INPUT_0] = SJIS_STAR " " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor " SJIS_STAR " SELECT perfis padrao",
		[MENU_STATUS_CONTROLS_INPUT_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " Ajuda      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_CONTROLS_INPUT_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   Ajuda     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_CONTROLS_INPUT_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     Ajuda    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_CONTROLS_INPUT_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       Ajuda   " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",

		[MENU_TITLE_CONTROLS_INPUT] = "[" EMUNAME_VERSION "] - Controles",

		// VIDEO OPTIONS
		[MENU_ICONS_VIDEO] = "VIDEO",
		[MENU_ICONS_VIDEO_MODE] = "Modo de video",
		[MENU_ICONS_VIDEO_MODE_HELP] = "Altera a proporcao da tela.\n4:3 e recomendado.",
		[MENU_ICONS_VIDEO_ENGINE] = "Motor grafico",
		[MENU_ICONS_VIDEO_ENGINE_HELP] = "Aceleracao por hardware\nnem sempre e a mais rapida.",
		[MENU_ICONS_VIDEO_SLIMITONOFF] = "Limitar velocidade",
		[MENU_ICONS_VIDEO_SLIMITONOFF_HELP] = "Ativa limite de velocidade\ndo jogo.",
		[MENU_ICONS_VIDEO_SLIMITVALUE] = "FPS limite",
		[MENU_ICONS_VIDEO_SLIMITVALUE_HELP] = "Usado apenas se o limite\nde velocidade estiver ligado.",
		[MENU_ICONS_VIDEO_FSKIP] = "Frameskip",
		[MENU_ICONS_VIDEO_FSKIP_HELP] = "Use um valor fixo se algum\nsprite desaparecer.",
		[MENU_ICONS_VIDEO_SMOOTHING] = "Suavizacao",
		[MENU_ICONS_VIDEO_SMOOTHING_HELP] = "Recomendado ligado, nao\ncusta desempenho.",
		[MENU_ICONS_VIDEO_VSYNC] = "VSync",
		[MENU_ICONS_VIDEO_VSYNC_HELP] = "Consome bastante FPS,\nrecomendado desligado.",
		[MENU_ICONS_VIDEO_PALASNTSC] = "PAL como NTSC",
		[MENU_ICONS_VIDEO_PALASNTSC_HELP] = "Forca jogos PAL em 224\nlinhas como NTSC.",
		[MENU_ICONS_VIDEO_GAMMA] = "Correcao gama",
		[MENU_ICONS_VIDEO_GAMMA_HELP] = "Deixa a imagem mais clara.",
		[MENU_ICONS_VIDEO_SCRCALIB] = "Calibrar tela",
		[MENU_ICONS_VIDEO_SCRCALIB_HELP] = "Ajusta posicao e tamanho\npara reduzir bordas pretas.",
		[MENU_ICONS_VIDEO_SHOWFPS] = "Mostrar FPS",
		[MENU_ICONS_VIDEO_SHOWFPS_HELP] = "Linha 1: frames emulados.\nLinha 2: FPS reais.",

		[MENU_VIDEO_MODE_1_1] = "1:1",
		[MENU_VIDEO_MODE_ZOOM_FIT] = "ajustar zoom",
		[MENU_VIDEO_MODE_ZOOM_4_3RD] = "zoom 4/3",
		[MENU_VIDEO_MODE_ZOOM_WIDE] = "zoom wide",
		[MENU_VIDEO_MODE_FULLSCREEN] = "tela cheia",
		[MENU_VIDEO_MODE_FULLSCREEN_CLIPPED] = "tela cheia cortada",
		[MENU_VIDEO_ENGINE_APPROX] = "soft. aprox.",
		[MENU_VIDEO_ENGINE_ACCUR] = "soft. preciso",
		[MENU_VIDEO_ENGINE_ACCEL] = "acel. PSP",
		[MENU_VIDEO_ENGINE_ACCEL_ACCUR] = "acel. PSP + soft. prec.",
		[MENU_VIDEO_ENGINE_ACCEL_APPROX] = "acel. PSP + soft. aprox.",
		[MENU_VIDEO_SLIMITVALUE_AUTO] = "AUTO (detecta PAL/NTSC)",
		[MENU_VIDEO_FSKIP_MODE_AUTO] = "auto abaixo de %d",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_AUTO] = "   auto abaixo do valor",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_FIXED] = "   fixo",

		[MENU_STATUS_VIDEO_SCRCALIB] = "PAD: POSICAO " SJIS_STAR " ANALOG.: TAMANHO " SJIS_STAR " " SJIS_TRIANGLE " padrao " SJIS_STAR " %s Sair",

		// SOUND OPTIONS
		[MENU_ICONS_SOUND] = "SOM",
		[MENU_ICONS_SOUND_MODE] = "Modo de som",
		[MENU_ICONS_SOUND_MODE_HELP] = "Nao emulado e mais rapido,\nmas alguns jogos travam.",
		[MENU_ICONS_SOUND_FREQ] = "Frequencia",
		[MENU_ICONS_SOUND_FREQ_HELP] = "Menor = mais rapido.\nMaior = melhor qualidade.",
		[MENU_ICONS_SOUND_APURATIO] = "Ciclos APU",
		[MENU_ICONS_SOUND_APURATIO_HELP] = "Para usuarios avancados.",
		// MISC OPTIONS
		[MENU_ICONS_MISC] = "OUTROS",
		[MENU_ICONS_MISC_FILEVIEWER] = "Ver arquivo",
		[MENU_ICONS_MISC_FILEVIEWER_HELP] = "Visualizador de texto\nsimples.",
		[MENU_ICONS_MISC_PSPCLOCK] = "Clock do PSP",
		[MENU_ICONS_MISC_PSPCLOCK_HELP] = "Acima de 222MHz nao e\noverclock. Seguro, mas gasta\nmais bateria.",
		[MENU_ICONS_MISC_HACKDEBUG] = "Menu hack/debug",
		[MENU_ICONS_MISC_HACKDEBUG_HELP] = "Para usuarios avancados.\nAjustes de render e velocidade.",
		[MENU_ICONS_MISC_SNAPSHOT] = "Captura de tela",
		[MENU_ICONS_MISC_SNAPSHOT_HELP] = "Salva captura da tela atual\ndo jogo.",
		[MENU_ICONS_MISC_SWAPBG] = "Trocar fundo",
		[MENU_ICONS_MISC_SWAPBG_HELP] = "Troca o fundo usando\nDATA/logo.zip.",
		[MENU_ICONS_MISC_BGMUSIC] = "Musica no menu",
		[MENU_ICONS_MISC_BGMUSIC_HELP] = "Exige PSP em 300MHz.\nArquivos SPC em\nDATA/music.zip.",
		[MENU_ICONS_MISC_BGFX] = "Efeito de fundo",
		[MENU_ICONS_MISC_BGFX_HELP] = "Grade animada de fundo\nno estilo Indigo Pixel.",
		[MENU_ICONS_MISC_PADBEEP] = "Som nos botoes",
		[MENU_ICONS_MISC_PADBEEP_HELP] = "Emite beep ao navegar no\nmenu e biblioteca.",
		[MENU_ICONS_MISC_AUTOSTART] = "Auto-iniciar ultima ROM",
		[MENU_ICONS_MISC_AUTOSTART_HELP] = "Se [sim], a ultima ROM\naberta inicia direto ao\nabrir o emulador.",
		[MENU_ICONS_MISC_OSK] = "Teclado (OSK)",
		[MENU_ICONS_MISC_OSK_HELP] = "Danzeff e util no PSP.\nOficial SCE e melhor em\nePSP/PPSSPP.",

		[MENU_MUSIC_SWAPBG_NODATA] = "Sem dados",
		[MENU_MISC_SWAPBG_RAND] = "   Aleatorio",

		[MENU_MISC_OSK_DANZEFF] = "Danzeff",
		[MENU_MISC_OSK_OFFICIAL] = "Oficial",

		[MENU_STATUS_MISC_HACKDEBUG] = "%s Menu Princ.  ",
		[MENU_STATUS_MISC_HACKDEBUG_FUNC] = "%s OK     " SJIS_STAR "    %s Menu Princ.  ",
		[MENU_STATUS_MISC_HACKDEBUG_0] = SJIS_STAR "    " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",

		[MENU_STATUS_MISC_HACKDEBUG_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " Ajuda      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   Ajuda     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     Ajuda    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       Ajuda   " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " Selec. " SJIS_LEFT "," SJIS_RIGHT " Mudar valor",

		[MENU_TITLE_MISC_HACKDEBUG] = "[" EMUNAME_VERSION "] - Menu",

		// CHEATS
		[MENU_ICONS_CHEATS] = "CHEATS",
		[MENU_ICONS_CHEATS_ADDRAW] = "Add codigo RAW",
		[MENU_ICONS_CHEATS_ADDRAW_HELP] = "Adiciona codigo RAW",
		[MENU_ICONS_CHEATS_ADDGG] = "Add codigo Game Genie",
		[MENU_ICONS_CHEATS_ADDGG_HELP] = "Adiciona codigo Game Genie",
		[MENU_ICONS_CHEATS_ADDPAR] = "Add Pro Action Replay",
		[MENU_ICONS_CHEATS_ADDPAR_HELP] = "Adiciona codigo PAR",
		[MENU_ICONS_CHEATS_ADDGF] = "Add codigo GoldFinger",
		[MENU_ICONS_CHEATS_ADDGF_HELP] = "Adiciona codigo GoldFinger",
		[MENU_ICONS_CHEATS_DISABLE] = "Desativar codigo",
		[MENU_ICONS_CHEATS_DISABLE_HELP] = "Desativa o codigo",
		[MENU_ICONS_CHEATS_DISABLEALL] = "Desativar todos",
		[MENU_ICONS_CHEATS_DISABLEALL_HELP] = "Desativa todos os codigos",
		[MENU_ICONS_CHEATS_ENABLE] = "Ativar codigo",
		[MENU_ICONS_CHEATS_ENABLE_HELP] = "Ativa o codigo",
		[MENU_ICONS_CHEATS_ENABLEALL] = "Ativar todos",
		[MENU_ICONS_CHEATS_ENABLEALL_HELP] = "Ativa todos os codigos",
		[MENU_ICONS_CHEATS_REMOVE] = "Remover codigo",
		[MENU_ICONS_CHEATS_REMOVE_HELP] = "Remove o codigo",
		[MENU_ICONS_CHEATS_REMOVEALL] = "Remover todos",
		[MENU_ICONS_CHEATS_REMOVEALL_HELP] = "Remove todos os codigos",
		// ABOUT
		[MENU_ICONS_ABOUT] = "SOBRE",
		[MENU_ICONS_ABOUT_CREDITS] = "Creditos",
		[MENU_ICONS_ABOUT_VERSION] = "Info da versao",

		[MENU_ABOUT_VERSION_TIMESTAMP] = "Compilado em %s",
		[MENU_ABOUT_VERSION_GCCVER] = "Com GCC %s",

		//Others
		// Adhoc
		[ADHOC_CONNECTING] = "Conectando...\n",
		[ADHOC_SELECTORRETURN] = "Escolha um servidor ou triangulo para voltar",
		[ADHOC_WAITING] = "Aguardando %s aceitar a conexao\nPara cancelar aperte O\n",
		[ADHOC_REQUESTED] = "%s pediu conexao\nPara aceitar aperte X, cancelar aperte O\n",
		[ADHOC_CONNECTED] = "Conectado",
		[ADHOC_STATE] = "  estado da conexao %d de 1\n",
		[ADHOC_UNKNOWNCOMMAND] = "Comando desconhecido %02X !",
		[ADHOC_SYNCLOST_SERVER] = "SERVIDOR perdeu sinc.: ressinc.!!!",
		[ADHOC_SYNCLOST_CLIENT] = "CLIENTE perdeu sinc.: ressinc.!!!",
		[ADHOC_CLOSING] = "encerrando conexao",
		[ADHOC_DRIVERLOAD_ERR] = "Erro ao carregar driver de rede",
		[ADHOC_INIT_ERR] = "Erro ao iniciar jogo adhoc\n",
		[ADHOC_LOST_CONNECTION] = "Conexao perdida!",
		[ADHOC_CORRUPTED_PKT] = "pct corrompido",
		[ADHOC_STATE_SIZE] = "tam. state : %d",
		[ADHOC_FILE_ERR_RECEIVING] = "erro de arquivo ao receber state!",
		[ADHOC_FILE_ERR_SENDING] = "erro de arquivo ao enviar state!",
		[ADHOC_STILL] = "restam : %d",
		[ADHOC_WAITING_OTHER] = "Aguardando outro jogador\n\nAperte " SJIS_TRIANGLE " para sair do netplay\n",
		[ADHOC_NETWORKERR_1] = "erro de rede 1",
		[ADHOC_CANNOTFIND] = "savestate nao encontrado!",
		[ADHOC_FLUSHING] = "limpando rede, aguarde alguns segundos",
		// LOAD/SAVE
		[LOADSAVE_AUTOSAVETIMER] = "Auto-salvando...",
		[LOADSAVE_EXPORTS9XSTATE] = "Arquivo ShadowSneS encontrado",
		// VIDEO
		[VIDEO_ENGINE_APPROX] = "Modo simples : soft. aprox.",
		[VIDEO_ENGINE_ACCUR] = "Modo simples : soft. preciso",
		[VIDEO_ENGINE_ACCEL] = "Modo simples : acel. PSP",
		[VIDEO_ENGINE_ACCEL_ACCUR] = "Misto : acel. PSP + soft. prec.",
		[VIDEO_ENGINE_ACCEL_APPROX] = "Misto : acel. PSP + soft. aprox.",
		[VIDEO_FSKIP_AUTO] = "Frameskip : AUTO",
		[VIDEO_FSKIP_MANUAL] = "Frameskip : %d",
		// Scroll Message
		[SCROLL_TITLE] = "   ,   mover -  ,  modo rapido",
		[SCROLL_STATUS_0] = "Linha %d/%d  -  Pag. %d/%d",
		[SCROLL_STATUS_1] = "   sair,        ajuda ",
		[SCROLL_HELP] = "ShadowSneS - leitor\n\n"
			SJIS_TRIANGLE " Buscar, %s proximo, " SJIS_SQUARE " anterior\n"
			SJIS_UP "," SJIS_DOWN " rolar texto, L,R mais rapido\n%s sair\n\n"
			"A ultima posicao e mantida ao reabrir o mesmo arquivo.\nEla reinicia se outro arquivo for aberto.\n\n"
			"Aperte %s",
		[SCROLL_SEARCHING] = "Buscando...",
		[SCROLL_STRNOTFOUND] = "Texto nao encontrado!",
		[SCROLL_DISCLAIMER] = "Aviso",
		[SCROLL_OSK_DESC] = "Digite texto para buscar",
		//Settings
		[SETTINGS_NOTCOMPLETE] = "!!Arquivo de config. incompleto!!\n\nProvavelmente de versao anterior.\n\nNovas opcoes usarao valores padrao",
		[SETTINGS_NOTFOUND] = "Config. nao encontrada, usando padrao",
		[SETTINGS_FORCING_DEFAULT] = "Forcando config. padrao",
		[SETTINGS_IGNORED] = "ini de versao antiga incompativel, ignorado!",
		[SETTINGS_FOUND] = "Config. encontrada!\n\n""%s""",
		[SETTINGS_DIFF] = "ini de uma versao diferente.",
		//Others
		[APU_DEBUGGING] = "DEPURACAO APU",
		[BGMUSIC_PLAYING] = "Tocando arquivo spc...",
		[FOUND_SRAM] = "Arquivo SRAM encontrado",
		[CANCEL] = "CANCELAR",
		[INPUTBOX_OK] = "\n\n      Fechar",
#ifdef ME_SOUND
		[BAT_ISLOW] = "Bateria baixa, salvamento desativado (SRAM, states e config.).\n\nEsta janela fecha em 3 segundos.",
#else
		[BAT_ISLOW] = "Bateria baixa, salvamento desativado (SRAM, states e config.).\n\nVoce pode suspender o PSP e carregar depois.\n\nEsta janela fecha em 3 segundos.",
#endif
		[CONV_DONE] = "conversao concluida",
		[ROM_LIED] = "ROM mentiu o tipo! Tentando de novo.",
		[LOADING_ROM] = "Carregando %dKo...",
		[TYPE] = "Tipo",
		[MODE] = "Modo",
		[COMPANY] = "Empresa",
#ifdef _BSX_151_
		[SRAM_NOTFOUND] = "SRAM nao encontrada: BS-X.srm foi lido.",
		[SRAM_BSX_NOTFOUND] = "SRAM e BS-X.srm nao encontrados.",
#endif
		[CORRUPT] = "Corrompido",
		[ROM_ONLY] = "Apenas ROM",
		[EXTENDING] = "Estendendo",
		[EXTENDING_TARGET] = "Estendendo alvo de %d para %d\n",
		[INIT_OSK] = "Iniciando OSK...",
	},
	[MSG_JA] = {
	//japanese
		//error
		[ERR_OUT_OF_MEM] = "メモリ外です。",
		[ERR_READ_MEMSTICK] = "メモリースティックの読み込みでエラーが発生しました。\nメモリースティックを確認してください。\n(PCのカードリーダーを使ってください)\nメモリースティックが破損している可能\性があります。",

		[ERR_INIT_SNES] = "メモリの問題でSFCを初期化できません",
		[ERR_LOADING_ROM] = "ROM読み込みエラー",
		[ERR_INIT_GFX] = "グラフィックスを初期化できません",

		[ERR_CANNOT_ALLOC_MEM] = "メモリを割り当てられません",

		[ERR_USB_STARTING_USBBUS] = "USBバスドライバ開始エラー (0x%08X)\n",
		[ERR_USB_STARTING_USBMASS] = "USB大容量記憶装置ドライバ開始エラー (0x%08X)\n",
		[ERR_USB_SETTING_CAPACITY] = "USB大容量記憶装置ドライバ容量設定エラー (0x%08X)\n",
		//confirm
		[ASK_EXIT] = "ShadowSneSを終了しますか?",
		[ASK_DELETE] = "ファイルを削除しますか?",
		[ASK_SAVEDIR] = "セーブディレクトリが見つかりません。\n"
			"このエミュレーターがあるディレクトリに作成するには" SJIS_CIRCLE "ボタンを押してください。\n"
			"SAVEDATAディレクトリに作成するには" SJIS_CROSS "ボタンを押してください。\n",
		//info
		[INFO_USB_ON] = "USBが有効化されました",
		[INFO_USB_OFF] = "USBが無効化されました",
		[INFO_DELETING] = "削除しています...",
		[INFO_EXITING] = "終了しています。しばらくお待ちください...",
		//filer
		[FILER_STATUS_CANEXIT1] = "%s 実行 " SJIS_SQUARE " 標準設定で実行  " SJIS_STAR "  %s ゲームに戻る  "  SJIS_STAR "  " SJIS_TRIANGLE " %s  "  SJIS_STAR "  十\字 移動",
		[FILER_STATUS_NOEXIT1] = "%s 実行 " SJIS_SQUARE " 標準設定で実行  "  SJIS_STAR "  " SJIS_TRIANGLE " %s          " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT " リストを移動",
		[FILER_STATUS_CANEXIT2] = "%s 実行 %s ゲームに戻る " SJIS_TRIANGLE " %s  " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT " リストを移動",
		[FILER_STATUS_NOEXIT2] = "%s 実行 " SJIS_TRIANGLE " %s                  " SJIS_UP "," SJIS_DOWN "," SJIS_LEFT "," SJIS_RIGHT " リストを移動",

		[FILER_STATUS_PARDIR] = "上へ",

		[FILER_TITLE] = "[" EMUNAME_VERSION "] - ファイル選択",

		[FILER_HELP_WINDOW1] = "標準と通信対戦モードを切り替える",
		[FILER_HELP_WINDOW2] = "にはSTARTを押してください",
#ifdef FW3X
		[FILER_HELP_WINDOW3] = " ",
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW4] = "終了するにはHOMEを押してください",
#else
		[FILER_HELP_WINDOW4] = "終了するにはL+Rを押してください",
#endif
#else
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW3] = "終了するにはHOMEを押してください",
#else
		[FILER_HELP_WINDOW3] = "終了するにはL+Rを押してください",
#endif
		[FILER_HELP_WINDOW4] = "USBｵﾝｵﾌ切り替えにRを押してください",
#endif


		[FILER_HELP_WINDOW5] = "削除するにはSELECTを押してください",

		[FILE_IPS_APPLYING] = "IPSパッチが見つかりました : %s\nサイズ : %dKo\n適用しています....",
		[FILE_IPS_PATCHSUCCESS] = "IPSパッチの適用に成功しました",

		[MENU_STATUS_GENERIC_MSG1] = "戻るには%sを押してください",
		[MENU_STATUS_GENERIC_NEEDRELOAD] = "変更を適用するには再読み込みが必要かもしれません",
		[MENU_STATUS_GENERIC_NEEDRESET] = "変更を適用するにはリセットが必要かもしれません",
		[MENU_STATUS_GENERIC_CHANGEMUSIC] = "音楽を変えるにはSELECTボタンを、",

		[MENU_TITLE_GENERIC_BAT] = "電池",
		[MENU_TITLE_GENERIC_BAT_TIME] = "(%02d時間%02d分)",
		[MENU_TITLE_GENERIC_BAT_TEMP] = " 温度.%d℃",
		[MENU_TITLE_GENERIC_BAT_PLG] = "AC.",
		[MENU_TITLE_GENERIC_BAT_CHRG] = "充電中.",
		[MENU_TITLE_GENERIC_BAT_LOW] = "残量低下.",

		[MENU_CHANGE_VALUE] = "  ,   値を変更",
		[MENU_CHANGE_VALUE_WITH_FAST] = "  ,   値を変更   -    ,  高速",
		[MENU_CANCEL_VALIDATE] = "  ,   キャンセル -    適用",
		[MENU_DEFAULT_VALUE] = "   標準値",
		[MENU_YES] = "はい",
		[MENU_NO] = "いいえ",
		[MENU_NOT_IMPLEMENTED] = "まだ実装されていません。\n\n",

		[MENU_SOUND_MODE_NOTEMUL] = "エミュレートしない",
		[MENU_SOUND_MODE_EMULOFF] = "エミュレートするが出力しない",
		[MENU_SOUND_MODE_EMULON] = "エミュレートし、出力する",

		[MENU_STATE_CHOOSEDEL] = "削除するスロットを選んでください",
		[MENU_STATE_CHOOSELOAD] = "読み込むスロットを選んでください",
		[MENU_STATE_CHOOSESAVE] = "保存するスロットを選んでください",
		[MENU_STATE_FREESLOT] = "空き",
		[MENU_STATE_SCANNING] = "使用済みスロットを調べています...",


		[ERR_INIT_OSK] = "OSKを初期化できません",
		[ERR_ADD_CODE] = "チートコードを追加できません。既に入力されているコードが多すぎます。",

		[MENU_CHEATS_ENTERGF] = "GoldFingerコードを入力してください",
		[MENU_CHEATS_ENTERPAR] = "プロアクションリプレイコードを入力してください",
		[MENU_CHEATS_ENTERGG] = "Game Genieコードを入力してください",
		[MENU_CHEATS_ENTERRAW] = "RAWコードを入力してください\n書式 : アドレス - 新しい値",
		[MENU_CHEATS_ENTERNAME] = "名前を入力してください",
		[MENU_CHEATS_CONFIRMREMALL] = "すべてのコードを削除しますか?",
		[MENU_CHEATS_PREVPAGE] = "L - 前のページ",
		[MENU_CHEATS_NEXTPAGE] = "R - 次のページ",

		[MENU_STATE_CONFIRMLOAD] = "現在のゲーム進行が失われます。\n続行しますか?",
		[MENU_STATE_CONFIRMDELETE] = "このステートセーブを削除しますか?",
		[MENU_STATE_CONFIRMSAVE] = "このステートセーブに上書きしますか?",
		[MENU_STATE_ISSAVING] = "ステートセーブしています...",
		[MENU_STATE_ISLOADING] = "状態を読み込んでいます...",
		[MENU_STATE_ISDELETING] = "削除しています...",
		[MENU_STATE_ISIMPORTING] = "ステートセーブをインポートしています...",
		[MENU_STATE_ISEXPORTINGS9X] = "SNES9Xステートセーブをエクスポートしています...",
		[MENU_STATE_NOSTATE] = "使用可能\なステートセーブがありません",
		[MENU_STATE_AUTOSAVETIMER] = "%d分毎",
		[MENU_STATE_AUTOSAVETIMER_OFF] = "オフ",
		[MENU_STATE_WARNING_LOWBAT] = "電池残量が低下しています。\nセーブ中に電源が切れるとメモリースティックが破損する可能\性があります。\n続行しますか?",
		[MENU_GAME_SAVINGDEFAULTSETTINGS] = "現在の設定を標準設定として保存しています",
		[MENU_GAME_CONFIRMRESET] = "SFCをリセットしますか?",
		[MENU_MISC_SAVINGJPEG] = "JPEGスナップショットを保存しています...",

		[MENU_MISC_BGMUSIC_RAND] = "ランダムに再生",
		[MENU_MISC_BGMUSIC_ORDER] = "順に再生",

		[MENU_MISC_BGMUSIC_UNKNOWN] = "不明",
		[MENU_MISC_BGMUSIC_GAMETITLE] = "ゲーム : ",
		[MENU_MISC_BGMUSIC_TITLE] = "題名 : ",
		[MENU_MISC_BGMUSIC_AUTHOR] = "作者 : ",


		// GAME
		[MENU_ICONS_GAME] = "ゲーム",
		[MENU_ICONS_GAME_RESET] = "SFCをリセットする",
		[MENU_ICONS_GAME_NEW] = "新しいゲームを読み込む",
		[MENU_ICONS_GAME_DEFAULTSETTINGS] = "標準設定を作成する",
		[MENU_ICONS_GAME_DEFAULTSETTINGS_HELP] = "現在の設定を特別に設定ファイル\nがない全てのROMに使われる\n標準設定として保存します。",
		[MENU_ICONS_GAME_EXIT] = "ShadowSneSを終了する",
		// LOAD/SAVE
		[MENU_ICONS_LOADSAVE] = "ロード/セーブ",
		[MENU_ICONS_LOADSAVE_LOADSTATE] = "ステートロード",
		[MENU_ICONS_LOADSAVE_LOADSTATE_HELP] = "以前保存したステートセーブを\n読み込みます。"
			"ステートセーブは\nSFCのスナップショットのような\nもので、すべて保存されます。",
		[MENU_ICONS_LOADSAVE_SAVESTATE] = "ステートセーブ",
		[MENU_ICONS_LOADSAVE_SAVESTATE_HELP] = "ステートセーブします。",
		[MENU_ICONS_LOADSAVE_DELETESTATE] = "ステートセーブを削除",
		[MENU_ICONS_LOADSAVE_DELETESTATE_HELP] = "ステートセーブのセーブデータを\n削除します。",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE] = "ステートセーブをインポート",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE_HELP] = "uosnes9xや以前のバージョンから\nステートセーブのセーブデータを\nインポートします。",

		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE] = "SNES9Xのステートセーブにエクスポート",
		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE_HELP] = "SNES9Xフォーマットを使って\nステートセーブのセーブデータを\nエクスポートします。",

		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER] = "オートステートセーブタイマー",
		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER_HELP] = "定期的にオートステートセーブを\nさせます。",
		[MENU_ICONS_LOADSAVE_AUTOSRAM] = "SRAM更新時のオートセーブ",
		[MENU_ICONS_LOADSAVE_AUTOSRAM_HELP] = "変更が行われるたびにSRAMが\n保存されるようにします。",
		// CONTROLS
		[MENU_ICONS_CONTROLS] = "コントローラ",
		[MENU_ICONS_CONTROLS_REDEFINE] = "再設定",
		[MENU_ICONS_CONTROLS_REDEFINE_HELP] = "ボタン割り当てを再設定します。",
		[MENU_ICONS_CONTROLS_INPUT] = "エミュレートするコントローラ",
		[MENU_ICONS_CONTROLS_INPUT_HELP] = "現在有効にするSFCコントローラを\n選んでください。",

		[MENU_CONTROLS_INPUT] = "コントローラ %d",
		[MENU_CONTROLS_INPUT_PRESS] = "%sに割り当てるボタンを押してください",
		[MENU_CONTROLS_INPUT_NOFORMENU] = "メニューにアクセスするために設定されたボタンありません。\nボタンを選んでください。",
#ifdef HOME_HOOK
		[MENU_CONTROLS_INPUT_DEFAULT] = "標準プロファイルを選択してください\n\n"
			SJIS_CROSS " - 標準, SFCの十\字ボタンがPSPの十\字ボタンに割り当てられます。\n\n"
			SJIS_CIRCLE " - 標準, SFCの十\字ボタンがPSPのアナログスティックに割り当てられます。\n\n"
			SJIS_SQUARE " - 標準, SFCの十\字ボタンがPSPの十\字ボタンとアナログスティックに割り当てられます。\n\n"
			SJIS_TRIANGLE " キャンセル\n",
#else
		[MENU_CONTROLS_INPUT_DEFAULT] = "標準プロファイルを選択してください\n\n"
			SJIS_CROSS " - 標準, SFCの十\字ボタンがPSPの十\字ボタンに割り当てられます。\nメニューはアナログスティック左に割り当てます。\n\n"
			SJIS_CIRCLE " - 標準, SFCの十\字ボタンがPSPのアナログスティックに割り当てられます。\nメニューは十\字ボタン左に割り当てます。\n\n"
			SJIS_SQUARE " - Default, SFCの十\字ボタンがPSPの十\字ボタンとアナログスティックに割り当てられます。\nメニューはL+Rトリガーに割り当てます。\n\n"
			SJIS_TRIANGLE " キャンセル\n",
#endif

		[MENU_STATUS_CONTROLS_INPUT] = "%s 検出モード  " SJIS_STAR " %s メニュー ",
		[MENU_STATUS_CONTROLS_INPUT_0] = SJIS_STAR " " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更  " SJIS_STAR " SELECT 標準設定",
		[MENU_STATUS_CONTROLS_INPUT_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " ヘルプ       " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_CONTROLS_INPUT_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   ヘルプ      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_CONTROLS_INPUT_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     ヘルプ     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_CONTROLS_INPUT_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       ヘルプ    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",

		[MENU_TITLE_CONTROLS_INPUT] = "[" EMUNAME_VERSION "] - 入力設定",

		// VIDEO OPTIONS
		[MENU_ICONS_VIDEO] = "ビデオ",
		[MENU_ICONS_VIDEO_MODE] = "出力モード",
		[MENU_ICONS_VIDEO_MODE_HELP] = "アスペクト比を変更します。\n4:3が推薦されます。",
		[MENU_ICONS_VIDEO_ENGINE] = "エンジン",
		[MENU_ICONS_VIDEO_ENGINE_HELP] = "ハードウェアクセラレートモードが\nいつも最速なわけではありません。",
		[MENU_ICONS_VIDEO_SLIMITONOFF] = "速度制限切り替え",
		[MENU_ICONS_VIDEO_SLIMITONOFF_HELP] = "ゲームの速度を制限するには\nオンにしてください。",
		[MENU_ICONS_VIDEO_SLIMITVALUE] = "FPS速度制限",
		[MENU_ICONS_VIDEO_SLIMITVALUE_HELP] = "速度制限がオンのときのみ\n使われます。",
		[MENU_ICONS_VIDEO_FSKIP] = "フレームスキップ",
		[MENU_ICONS_VIDEO_FSKIP_HELP] = "表\示されないスプライトがある\n場合は固定値を選んでください。",
		[MENU_ICONS_VIDEO_SMOOTHING] = "スムーシング",
		[MENU_ICONS_VIDEO_SMOOTHING_HELP] = "何の影響もないときのみ\nオンにすべきです。",
		[MENU_ICONS_VIDEO_VSYNC] = "垂直同期",
		[MENU_ICONS_VIDEO_VSYNC_HELP] = "これは多くのFPSを犠牲にする\nのでオフにすべきです。",
		[MENU_ICONS_VIDEO_PALASNTSC] = "PALをNTSCとして描画する",
		[MENU_ICONS_VIDEO_PALASNTSC_HELP] = "PALのゲームを240本の垂直解像度\nの代わりに224本にしてNTSCの\nもののようにエミュレートする\nよう強制します。",
		[MENU_ICONS_VIDEO_GAMMA] = "ガンマ補正",
		[MENU_ICONS_VIDEO_GAMMA_HELP] = "より明るめな描画をさせます。",
		[MENU_ICONS_VIDEO_SCRCALIB] = "画面位置補正",
		[MENU_ICONS_VIDEO_SCRCALIB_HELP] = "邪魔な黒い枠を取り除くのに\n役立ちます。",
		[MENU_ICONS_VIDEO_SHOWFPS] = "FPS表\示",
		[MENU_ICONS_VIDEO_SHOWFPS_HELP] = "1行目はエミュレートされる\nフレーム数を表\示します。\n2行目は本当のFPSを表\示します。",

		[MENU_VIDEO_MODE_1_1] = "等倍",
		[MENU_VIDEO_MODE_ZOOM_FIT] = "画面に合わせて拡大",
		[MENU_VIDEO_MODE_ZOOM_4_3RD] = "4/3倍",
		[MENU_VIDEO_MODE_ZOOM_WIDE] = "ワイドに拡大",
		[MENU_VIDEO_MODE_FULLSCREEN] = "全画面表\示",
		[MENU_VIDEO_MODE_FULLSCREEN_CLIPPED] = "一部を切り取って全画面表\示",
		[MENU_VIDEO_ENGINE_APPROX] = "ほぼ正確なソ\フトウェア描画",
		[MENU_VIDEO_ENGINE_ACCUR] = "正確なソ\フトウェア描画",
		[MENU_VIDEO_ENGINE_ACCEL] = "PSPアクセラレータ",
		[MENU_VIDEO_ENGINE_ACCEL_ACCUR] = "PSPｱｸｾﾗﾚｰﾀ+正確なｿﾌﾄｳｪｱ描画",
		[MENU_VIDEO_ENGINE_ACCEL_APPROX] = "PSPｱｸｾﾗﾚｰﾀ+ほぼ正確なｿﾌﾄｳｪｱ描画",
		[MENU_VIDEO_SLIMITVALUE_AUTO] = "自動 (PAL/NTSCを判別する)",
		[MENU_VIDEO_FSKIP_MODE_AUTO] = "%d以下で自動的に変更",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_AUTO] = "   設定値以下で自動的に変更",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_FIXED] = "   固定",

		[MENU_STATUS_VIDEO_SCRCALIB] = "十\字ボタン : 画面位置 " SJIS_STAR " アナログスティック : 画面サイズ " SJIS_STAR " " SJIS_TRIANGLE " 標準 " SJIS_STAR " %s 終了",

		// SOUND OPTIONS
		[MENU_ICONS_SOUND] = "音声",
		[MENU_ICONS_SOUND_MODE] = "サウンドモード",
		[MENU_ICONS_SOUND_MODE_HELP] = "エミュレートしないのが最も\n高速ですが、いくつかのゲームは\n動作しません。",
		[MENU_ICONS_SOUND_FREQ] = "出力周波数",
		[MENU_ICONS_SOUND_FREQ_HELP] = "低いほうが速くなります。\n高いほうが音質がよくなります。",
		[MENU_ICONS_SOUND_APURATIO] = "APU周期比",
		[MENU_ICONS_SOUND_APURATIO_HELP] = "それが何をするか知っている\n高度なユーザー向けです。",
		// MISC OPTIONS
		[MENU_ICONS_MISC] = "その他",
		[MENU_ICONS_MISC_FILEVIEWER] = "ファイル表\示",
		[MENU_ICONS_MISC_FILEVIEWER_HELP] = "簡単なファイルビューワーです。",
		[MENU_ICONS_MISC_PSPCLOCK] = "PSPクロック速度",
		[MENU_ICONS_MISC_PSPCLOCK_HELP] = "222MHz以上はオーバークロック\nではありません。\n安全でも電池を速く消費します。",
		[MENU_ICONS_MISC_HACKDEBUG] = "ハック/デバッグメニュー",
		[MENU_ICONS_MISC_HACKDEBUG_HELP] = "高度なユーザー向けです。\n描画を調整してスピードを\n得るのに役立ちます。",
		[MENU_ICONS_MISC_SNAPSHOT] = "スナップショット",
		[MENU_ICONS_MISC_SNAPSHOT_HELP] = "現在のゲームの画面の\nスナップショットを撮ります。\nファイル一覧で使われます。",
		[MENU_ICONS_MISC_SWAPBG] = "背景切り替え",
		[MENU_ICONS_MISC_SWAPBG_HELP] = "DATA/logo.zipから\n背景を表\示します。",
		[MENU_ICONS_MISC_BGMUSIC] = "メニューBGM",
		[MENU_ICONS_MISC_BGMUSIC_HELP] = "メニューBGMはPSPを300MHzで\n動作させる必要があります。\n音楽はDATA/music.zipから再生し\nます。SPCフォーマットのみです。",
		[MENU_ICONS_MISC_BGFX] = "メニューバックグラウンドCG",
		[MENU_ICONS_MISC_BGFX_HELP] = "PS2DEV spline sampleの素敵な\nCGです。",
		[MENU_ICONS_MISC_PADBEEP] = "パッドビープ",
		[MENU_ICONS_MISC_PADBEEP_HELP] = "ビープ音がメニューやファイル\n一覧を移動しているときに鳴り\nます。",
		[MENU_ICONS_MISC_AUTOSTART] = "ROMの自動起動",
		[MENU_ICONS_MISC_AUTOSTART_HELP] = "「はい」にすると、エミュレーター\nを起動したときに自動的に最後に\n起動したROMが起動します。",
		[MENU_ICONS_MISC_OSK] = "OSK",
		[MENU_ICONS_MISC_OSK_HELP] = "OSKは画面上のキーボードです。\nDanzeffはローマ字をPSPで入力\nする際に、公式OSKは日本語や\nePSPで入力する際に最適です。",

		[MENU_MUSIC_SWAPBG_NODATA] = "データがありません",
		[MENU_MISC_SWAPBG_RAND] = "   ランダム",

		[MENU_MISC_OSK_DANZEFF] = "Danzeff",
		[MENU_MISC_OSK_OFFICIAL] = "公式",

		[MENU_STATUS_MISC_HACKDEBUG] = "%s メインメニュー   ",
		[MENU_STATUS_MISC_HACKDEBUG_FUNC] = "%s OK     " SJIS_STAR "    %s メインメニュー   ",
		[MENU_STATUS_MISC_HACKDEBUG_0] = SJIS_STAR "    " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " ヘルプ       " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   ヘルプ      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     ヘルプ     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       ヘルプ    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選択 " SJIS_LEFT "," SJIS_RIGHT " 値を変更",

		[MENU_TITLE_MISC_HACKDEBUG] = "[" EMUNAME_VERSION "] - メニュー",

		// CHEATS
		[MENU_ICONS_CHEATS] = "チート",
		[MENU_ICONS_CHEATS_ADDRAW] = "RAWコード追加",
		[MENU_ICONS_CHEATS_ADDRAW_HELP] = "RAWコードを追加します。",
		[MENU_ICONS_CHEATS_ADDGG] = "Game Genieコード追加",
		[MENU_ICONS_CHEATS_ADDGG_HELP] = "Game Genieコードを追加します。",
		[MENU_ICONS_CHEATS_ADDPAR] = "プロアクションリプレイコード追加",
		[MENU_ICONS_CHEATS_ADDPAR_HELP] = "プロアクションリプレイコードを\n追加します。",
		[MENU_ICONS_CHEATS_ADDGF] = "GoldFingerコード追加",
		[MENU_ICONS_CHEATS_ADDGF_HELP] = "GoldFingerコードを追加します。",
		[MENU_ICONS_CHEATS_DISABLE] = "コード無効化",
		[MENU_ICONS_CHEATS_DISABLE_HELP] = "コードを無効化します。",
		[MENU_ICONS_CHEATS_DISABLEALL] = "全コード無効化",
		[MENU_ICONS_CHEATS_DISABLEALL_HELP] = "全てのコードを無効化します。",
		[MENU_ICONS_CHEATS_ENABLE] = "コード有効化",
		[MENU_ICONS_CHEATS_ENABLE_HELP] = "コードを有効にします。",
		[MENU_ICONS_CHEATS_ENABLEALL] = "全コード有効化",
		[MENU_ICONS_CHEATS_ENABLEALL_HELP] = "全てのコードを有効化します。",
		[MENU_ICONS_CHEATS_REMOVE] = "コード削除",
		[MENU_ICONS_CHEATS_REMOVE_HELP] = "コードを削除します。",
		[MENU_ICONS_CHEATS_REMOVEALL] = "全コード削除",
		[MENU_ICONS_CHEATS_REMOVEALL_HELP] = "全てのコードを削除します。",
		// ABOUT
		[MENU_ICONS_ABOUT] = "このソ\フトについて",
		[MENU_ICONS_ABOUT_CREDITS] = "クレジット",
		[MENU_ICONS_ABOUT_VERSION] = "バージョン情報",

		[MENU_ABOUT_VERSION_TIMESTAMP] = "ビルド日時 : %s",
		[MENU_ABOUT_VERSION_GCCVER] = "使用したGCC : %s",

		//Others
		// Adhoc
		[ADHOC_CONNECTING] = "接続しています...\n",
		[ADHOC_SELECTORRETURN] = "接続するサーバーを選ぶか," SJIS_TRIANGLE "ボタンで戻ってください。",
		[ADHOC_WAITING] = "%sが接続を承認するのを待っています。\nキャンセルするには%sボタンを押してください。\n",
		[ADHOC_REQUESTED] = "%sが接続を要求しています。\n接続を承認するには%sボタンを,キャンセルするには%sボタンを押してください。\n",
		[ADHOC_CONNECTED] = "接続しました",
		[ADHOC_STATE] = "  接続状況 %d/1\n",
		[ADHOC_UNKNOWNCOMMAND] = "不明なコマンド %02X です。",
		[ADHOC_SYNCLOST_SERVER] = "サーバー同期失敗 : 再同期します",
		[ADHOC_SYNCLOST_CLIENT] = "クライアント同期失敗 : 再同期します",
		[ADHOC_CLOSING] = "接続を閉じています",
		[ADHOC_DRIVERLOAD_ERR] = "ネットドライバ読み込みエラー",
		[ADHOC_INIT_ERR] = "アドホックゲームの初期化に問題が発生しました\n",
		[ADHOC_LOST_CONNECTION] = "接続を失いました",
		[ADHOC_CORRUPTED_PKT] = "破損したパケット",
		[ADHOC_STATE_SIZE] = "ステートデータサイズ : %d",
		[ADHOC_FILE_ERR_RECEIVING] = "ステートファイル受信エラー",
		[ADHOC_FILE_ERR_SENDING] = "ステートファイル送信エラー",
		[ADHOC_STILL] = "残り : %d",
		[ADHOC_WAITING_OTHER] = "他のプレイヤーを待っています\n\n接続を閉じ通信対戦をやめるには" SJIS_TRIANGLE "ボタンを押してください\n",
		[ADHOC_NETWORKERR_1] = "ネットワークエラー1",
		[ADHOC_CANNOTFIND] = "ステートセーブが見つかりません",
		[ADHOC_FLUSHING] = "ネットワークを消去しています。しばらくお待ちください。",
		// LOAD/SAVE
		[LOADSAVE_AUTOSAVETIMER] = "自動セーブしています...",
		[LOADSAVE_EXPORTS9XSTATE] = "ShadowSneSファイルが見つかりました",
		// VIDEO
		[VIDEO_ENGINE_APPROX] = "単一モード : ほぼ正確なソ\フトウェア描画",
		[VIDEO_ENGINE_ACCUR] = "単一モード : 正確なソ\フトウェア描画",
		[VIDEO_ENGINE_ACCEL] = "単一モード : PSPアクセラレータ",
		[VIDEO_ENGINE_ACCEL_ACCUR] = "複合モード : PSPアクセラレータ + 正確なソ\フトウェア描画",
		[VIDEO_ENGINE_ACCEL_APPROX] = "複合モード : PSPアクセラレータ + ほぼ正確なソ\フトウェア描画",
		[VIDEO_FSKIP_AUTO] = "フレームスキップ : 自動",
		[VIDEO_FSKIP_MANUAL] = "フレームスキップ : %d",
		// Scroll Message
		[SCROLL_TITLE] = "   ,    移動   -  ,  高速         ",
		[SCROLL_STATUS_0] = "%d/%d行目  -  %d/%dページ",
		[SCROLL_STATUS_1] = "   終了,        ヘルプ",
		[SCROLL_HELP] = "ShadowSneS - ファイルビューワー\n\n"
			SJIS_TRIANGLE "ボタンで検索し,その後%sボタンで次を検索," SJIS_SQUARE "ボタンで前を検索します。\n"
			SJIS_UP "," SJIS_DOWN "ボタンで文章をスクロールし, L,Rボタンでより早くスクロールします。\n%sで終了します。\n\n"
			"最後の位置は同じファイルが開かれれば維持されます。\nしかしほかのファイルを開くと元に戻ります。\n\n"
			"%sボタンを押してください",
		[SCROLL_SEARCHING] = "検索しています...",
		[SCROLL_STRNOTFOUND] = "文字列は見つかりませんでした",
		[SCROLL_DISCLAIMER] = "免責事項",
		[SCROLL_OSK_DESC] = "検索する文字列を入力してください",
		//Settings
		[SETTINGS_NOTCOMPLETE] = "※設定ファイルが完全ではありません※\n\n以前のバージョンのものの可能\性があります。\n\n新しい設定が標準値で設定されます。",
		[SETTINGS_NOTFOUND] = "設定が見つかりません。標準設定を使います。",
		[SETTINGS_FORCING_DEFAULT] = "強制的に標準設定を使用しています",
		[SETTINGS_IGNORED] = "以前の互換性のないバージョンのINIファイルです。ファイルは無視されました。",
		[SETTINGS_FOUND] = "設定が見つかりました\n\n""%s""",
		[SETTINGS_DIFF] = "異なるバージョンのINIファイルです。",
		//Others
		[APU_DEBUGGING] = "APUデバッグ",
		[BGMUSIC_PLAYING] = "SPCファイルを再生しています...",
		[FOUND_SRAM] = "SRAMファイルが見つかりました",
		[CANCEL] = "キャンセル",
		[INPUTBOX_OK] = "\n\n      閉じる",
#ifdef ME_SOUND
		[BAT_ISLOW] = "電池残量が低下しているため、現在SRAMや設定の保存、ステートセーブが無効にされています。\n\nこの画面は3秒で閉じます。",
#else
		[BAT_ISLOW] = "電池残量が低下しているため、現在SRAMや設定の保存、ステートセーブが無効にされています。\n\n"
			"PSPをスリープモードにしてあとで充電することができます。\n\nこの画面は3秒で閉じます。",
#endif
		[CONV_DONE] = "変換完了",
		[ROM_LIED] = "ROMから間違ったタイプの情報を取得しました。再試行します。",
		[LOADING_ROM] = "%dKo読み込んでいます...",
		[TYPE] = "タイプ",
		[MODE] = "モード",
		[COMPANY] = "制作会社",
#ifdef _BSX_151_
		[SRAM_NOTFOUND] = "SRAMファイルが見つかりませんでした。BS-X.srmが代わりに読み込まれます。",
		[SRAM_BSX_NOTFOUND] = "SRAMファイルが見つからず、BS-X.srmも見つかりませんでした。",
#endif
		[CORRUPT] = "不明",
		[ROM_ONLY] = "ROMのみ",
		[EXTENDING] = "適用範囲を拡大しています",
		[EXTENDING_TARGET] = "適用範囲を%dから%dに拡大しています\n",
		[INIT_OSK] = "OSKを初期化しています...",
	},
	[MSG_CH] = {
	//english
		//error
		[ERR_OUT_OF_MEM] = "内存溢出",
		[ERR_READ_MEMSTICK] = "Error reading memstick.\nPlease verify it (using a PC card reader), it may be corrupted.",

		[ERR_INIT_SNES] = "内存問題導致SFC無法初始化",
		[ERR_LOADING_ROM] = "讀取ROM出錯",
		[ERR_INIT_GFX] = "無法初始化圖像",

		[ERR_CANNOT_ALLOC_MEM] = "無法分配内存",

		[ERR_USB_STARTING_USBBUS] = "USB驅動錯誤 (0x%08X)\n",
		[ERR_USB_STARTING_USBMASS] = "USB大容量記憶設備驅動錯誤 (0x%08X)\n",
		[ERR_USB_SETTING_CAPACITY] = "USB大容量記憶設備驅動配置錯誤 (0x%08X)\n",
		//confirm
		[ASK_EXIT] = "是否退出ShadowSneS?",
		[ASK_DELETE] = "是否刪除文件?",
		[ASK_SAVEDIR] = "保存目録不存在\n"
			"保存在模擬器目録請按" SJIS_CIRCLE  "鍵。\n"
			"保存在SAVEDATA目録請按 " SJIS_CROSS "鍵。\n",
		//info
		[INFO_USB_ON] = "USB連接中",
		[INFO_USB_OFF] = "USB已断開",
		[INFO_DELETING] = "刪除中...",
		[INFO_EXITING] = "退出中，請稍等...",
		//filer
		[FILER_STATUS_CANEXIT1] = "%s 運行 " SJIS_SQUARE " 用默認設置運行  " SJIS_STAR "  %s 返回遊戲  "  SJIS_STAR "  " SJIS_TRIANGLE " %s  "  SJIS_STAR "  " SJIS_UP "" SJIS_DOWN "" SJIS_LEFT "" SJIS_RIGHT " 移動",
		[FILER_STATUS_NOEXIT1] = "%s 運行 " SJIS_SQUARE " 用默認設置運行  "  SJIS_STAR "  " SJIS_TRIANGLE " %s          " SJIS_UP "" SJIS_DOWN "" SJIS_LEFT "" SJIS_RIGHT " 移動",
		[FILER_STATUS_CANEXIT2] = "%s 運行 %s 返回遊戲 " SJIS_TRIANGLE " %s  " SJIS_UP "" SJIS_DOWN "" SJIS_LEFT "" SJIS_RIGHT ", 移動",
		[FILER_STATUS_NOEXIT2] = "%s 運行 " SJIS_TRIANGLE " %s                  " SJIS_UP "" SJIS_DOWN "" SJIS_LEFT "" SJIS_RIGHT ", 移動",

		[FILER_STATUS_PARDIR] = "上級目録",

		[FILER_TITLE] = "[" EMUNAME_VERSION "] - 文件選擇",

		[FILER_HELP_WINDOW1] = "按START鍵切換",
		[FILER_HELP_WINDOW2] = "聯機模式",
#ifdef FW3X
		[FILER_HELP_WINDOW3] = " ",
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW4] = "按HOME鍵退出",
#else
		[FILER_HELP_WINDOW4] = "按L+R鍵退出",
#endif
#else
#ifdef HOME_HOOK
		[FILER_HELP_WINDOW3] = "按HOME鍵退出",
#else
		[FILER_HELP_WINDOW3] = "按L+R鍵退出",
#endif
		[FILER_HELP_WINDOW4] = "按R鍵連接/断開USB",
#endif


		[FILER_HELP_WINDOW5] = "按SELECT鍵刪除文件",

		[FILE_IPS_APPLYING] = "發現IPS補丁: %s\n大小: %dKb\n執行中...",
		[FILE_IPS_PATCHSUCCESS] = "IPS補丁使用成功",

		[MENU_STATUS_GENERIC_MSG1] = "請按%s鍵返回",
		[MENU_STATUS_GENERIC_NEEDRELOAD] = "重新讀取遊戲后有效",
		[MENU_STATUS_GENERIC_NEEDRESET] = "重啓遊戲后有效",
		[MENU_STATUS_GENERIC_CHANGEMUSIC] = "按SELECT鍵切換音樂",

		[MENU_TITLE_GENERIC_BAT] = "電量",
		[MENU_TITLE_GENERIC_BAT_TIME] = "(%02d小時%02d分)",
		[MENU_TITLE_GENERIC_BAT_TEMP] = " 温度:%d℃",
		[MENU_TITLE_GENERIC_BAT_PLG] = "電源",
		[MENU_TITLE_GENERIC_BAT_CHRG] = "充電中",
		[MENU_TITLE_GENERIC_BAT_LOW] = "電量低",

		[MENU_CHANGE_VALUE] = "  ,   更改",
		[MENU_CHANGE_VALUE_WITH_FAST] = "  ,   更改 -  ,  快速",
		[MENU_CANCEL_VALIDATE] = "  ,   取消 -          確定",
		[MENU_DEFAULT_VALUE] = "   默認",
		[MENU_YES] = "是",
		[MENU_NO] = "否",
		[MENU_NOT_IMPLEMENTED] = "Not yet implemented.\n\n",

		[MENU_SOUND_MODE_NOTEMUL] = "沒有模擬",
		[MENU_SOUND_MODE_EMULOFF] = "關閉聲音",
		[MENU_SOUND_MODE_EMULON] = "輸出聲音",

		[MENU_STATE_CHOOSEDEL] = "選擇要刪除的存档",
		[MENU_STATE_CHOOSELOAD] = "選擇要讀取的存档",
		[MENU_STATE_CHOOSESAVE] = "選擇要保存的存档",
		[MENU_STATE_FREESLOT] = "可用",
		[MENU_STATE_SCANNING] = "正在搜索可用的存档...",


		[ERR_INIT_OSK] = "無法初始化OSK",
		[ERR_ADD_CODE] = "無法添加更多的金手指代碼",

		[MENU_CHEATS_ENTERGF] = "輸入GoldFinger代碼",
		[MENU_CHEATS_ENTERPAR] = "輸入Pro Action Replay代碼",
		[MENU_CHEATS_ENTERGG] = "輸入Game Genie代碼",
		[MENU_CHEATS_ENTERRAW] = "輸入RAW代碼\n格式: 地址 - 新値",
		[MENU_CHEATS_CONFIRMREMALL] = "是否刪除所有代碼?",
		[MENU_CHEATS_ENTERNAME] = "輸入名字",
		[MENU_CHEATS_PREVPAGE] = "L - 上頁",
		[MENU_CHEATS_NEXTPAGE] = "R - 下頁",

		[MENU_STATE_CONFIRMLOAD] = "当前的遊戲進度會消失\n是否繼續?",
		[MENU_STATE_CONFIRMDELETE] = "是否刪除当前存档?",
		[MENU_STATE_CONFIRMSAVE] = "是否要覆蓋当前存档?",
		[MENU_STATE_ISLOADING] = "正在讀取即時存档...",
		[MENU_STATE_ISSAVING] = "正在保存即時存档...",
		[MENU_STATE_ISDELETING] = "正在刪除...",
		[MENU_STATE_ISIMPORTING] = "正在導入存档...",
		[MENU_STATE_ISEXPORTINGS9X] = "正在導出SNES9X存档...",
		[MENU_STATE_NOSTATE] = "沒有可用的存档...",
		[MENU_STATE_AUTOSAVETIMER] = "毎%d分鐘.",
		[MENU_STATE_AUTOSAVETIMER_OFF] = "關",
		[MENU_STATE_WARNING_LOWBAT] = "電量低\n如果存档中途斷電，會破壞記憶棒\n是否繼續?",
		[MENU_GAME_SAVINGDEFAULTSETTINGS] = "保存当前設置為默認設置",
		[MENU_GAME_CONFIRMRESET] = "重啓SNES?",
		[MENU_MISC_SAVINGJPEG] = "正在保存JPEG截圖...",

		[MENU_MISC_BGMUSIC_RAND] = "隨機播放",
		[MENU_MISC_BGMUSIC_ORDER] = "順序播放",

		[MENU_MISC_BGMUSIC_UNKNOWN] = "未知",
		[MENU_MISC_BGMUSIC_GAMETITLE] = "遊戲: ",
		[MENU_MISC_BGMUSIC_TITLE] = "標題: ",
		[MENU_MISC_BGMUSIC_AUTHOR] = "作者: ",


		// GAME
		[MENU_ICONS_GAME] = "遊戲",
		[MENU_ICONS_GAME_RESET] = "重啓SNES",
		[MENU_ICONS_GAME_NEW] = "讀取新遊戲",
		[MENU_ICONS_GAME_DEFAULTSETTINGS] = "作成默認設置",
		[MENU_ICONS_GAME_DEFAULTSETTINGS_HELP] = "如果沒有特殊設置，将當前設置作\n為所有遊戲的默認設置。",
		[MENU_ICONS_GAME_EXIT] = "退出ShadowSneS",
		// LOAD/SAVE
		[MENU_ICONS_LOADSAVE] = "即時讀档/存档",
		[MENU_ICONS_LOADSAVE_LOADSTATE] = "即時讀档",
		[MENU_ICONS_LOADSAVE_LOADSTATE_HELP] = "讀取上一次的即時存档。\n即時存档保存了SFC的所有數據，\n包括截圖。",
		[MENU_ICONS_LOADSAVE_SAVESTATE] = "即時存档",
		[MENU_ICONS_LOADSAVE_SAVESTATE_HELP] = "即時存档",
		[MENU_ICONS_LOADSAVE_DELETESTATE] = "刪除存档",
		[MENU_ICONS_LOADSAVE_DELETESTATE_HELP] = "刪除存档",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE] = "導入存档",
		[MENU_ICONS_LOADSAVE_IMPORTSTATE_HELP] = "導入旧版或非官方版的存档數據。",

		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE] = "導出SNES9X存档",
		[MENU_ICONS_LOADSAVE_EXPORTS9XSTATE_HELP] = "導出SNES9X格式的存档數據。",

		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER] = "自動存档計時器",
		[MENU_ICONS_LOADSAVE_AUTOSAVETIMER_HELP] = "定時保存即時存档。",
		[MENU_ICONS_LOADSAVE_AUTOSRAM] = "自動更新SRAM",
		[MENU_ICONS_LOADSAVE_AUTOSRAM_HELP] = "允許毎次更改后保存SRAM。",
		// CONTROLS
		[MENU_ICONS_CONTROLS] = "手柄",
		[MENU_ICONS_CONTROLS_REDEFINE] = "設置",
		[MENU_ICONS_CONTROLS_REDEFINE_HELP] = "設置操作的按鍵",
		[MENU_ICONS_CONTROLS_INPUT] = "模擬輸入",
		[MENU_ICONS_CONTROLS_INPUT_HELP] = "選擇当前使用的手柄。",

		[MENU_CONTROLS_INPUT] = "%d號手柄",
		[MENU_CONTROLS_INPUT_PRESS] = "%s請輸入按鍵",
		[MENU_CONTROLS_INPUT_NOFORMENU] = "請選擇模擬器菜單的按鍵",
#ifdef HOME_HOOK
		[MENU_CONTROLS_INPUT_DEFAULT] = "請選默認配置文件: \n\n"
			SJIS_CROSS " - 默認, 使用PSP的十\字鍵作為SFC的十\字鍵。\n\n"
			SJIS_CIRCLE " - 默認, 使用PSP的搖杆作為SFC的十\字鍵。\n\n"
			SJIS_SQUARE " - 默認, 使用PSP的十\字鍵/搖杆作為SFC的十\字鍵。\n\n"
			SJIS_TRIANGLE " 取消\n",
#else
		[MENU_CONTROLS_INPUT_DEFAULT] = "選擇默認設置: \n\n"
			SJIS_CROSS " - 默認, 使用PSP的十\字鍵作為SFC的十\字鍵，搖杆左打開菜單。\n\n"
			SJIS_CIRCLE " - 默認, 使用PSP的搖杆作為SFC的十\字鍵，十\字鍵左打開菜單。\n\n"
			SJIS_SQUARE " - 默認, 使用PSP的十\字鍵/搖杆作為SFC的十\字鍵，L+R打開菜單。\n\n"
			SJIS_TRIANGLE " 取消\n",
#endif

		[MENU_STATUS_CONTROLS_INPUT] = "%s 檢測模式   " SJIS_STAR "  %s 返回  ",
		[MENU_STATUS_CONTROLS_INPUT_0] = SJIS_STAR "  " SJIS_UP "," SJIS_DOWN " 移動 " SJIS_LEFT "," SJIS_RIGHT " 更改  " SJIS_STAR "  SELECT 默認設置",
		[MENU_STATUS_CONTROLS_INPUT_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " 幇助       " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_CONTROLS_INPUT_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   幇助      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_CONTROLS_INPUT_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     幇助     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_CONTROLS_INPUT_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       幇助    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",

		[MENU_TITLE_CONTROLS_INPUT] = "[" EMUNAME_VERSION "] - 輸入控制",

		// VIDEO OPTIONS
		[MENU_ICONS_VIDEO] = "視頻",
		[MENU_ICONS_VIDEO_MODE] = "輸出模式",
		[MENU_ICONS_VIDEO_MODE_HELP] = "更改畫面比例。\n推薦4:3。",
		[MENU_ICONS_VIDEO_ENGINE] = "設備",
		[MENU_ICONS_VIDEO_ENGINE_HELP] = "硬件加速模式不一定總是最快的。",
		[MENU_ICONS_VIDEO_SLIMITONOFF] = "速度限制切換",
		[MENU_ICONS_VIDEO_SLIMITONOFF_HELP] = "限制遊戲的速度。",
		[MENU_ICONS_VIDEO_SLIMITVALUE] = "FPS速度限制",
		[MENU_ICONS_VIDEO_SLIMITVALUE_HELP] = "僅使用速度限制。",
		[MENU_ICONS_VIDEO_FSKIP] = "跳幀",
		[MENU_ICONS_VIDEO_FSKIP_HELP] = "如果出現圖像消失的情況，請選擇\n一個數値。",
		[MENU_ICONS_VIDEO_SMOOTHING] = "平滑",
		[MENU_ICONS_VIDEO_SMOOTHING_HELP] = "打開不會降低速度。",
		[MENU_ICONS_VIDEO_VSYNC] = "垂直同歩",
		[MENU_ICONS_VIDEO_VSYNC_HELP] = "會降低FPS，應該關閉。",
		[MENU_ICONS_VIDEO_PALASNTSC] = "PAL顯示為NTSC",
		[MENU_ICONS_VIDEO_PALASNTSC_HELP] = "強制使PAL遊戲的清晰高度顯示為\n240。",
		[MENU_ICONS_VIDEO_GAMMA] = "畫面修正",
		[MENU_ICONS_VIDEO_GAMMA_HELP] = "可調節顯示的亮度。",
		[MENU_ICONS_VIDEO_SCRCALIB] = "畫面位置修正",
		[MENU_ICONS_VIDEO_SCRCALIB_HELP] = "調節屏幕顯示的畫面位置。",
		[MENU_ICONS_VIDEO_SHOWFPS] = "顯示FPS",
		[MENU_ICONS_VIDEO_SHOWFPS_HELP] = "第一行顯示FPS，\n第二行顯示實際的FPS。",

		[MENU_VIDEO_MODE_1_1] = "原始",
		[MENU_VIDEO_MODE_ZOOM_FIT] = "縮放",
		[MENU_VIDEO_MODE_ZOOM_4_3RD] = "4:3",
		[MENU_VIDEO_MODE_ZOOM_WIDE] = "14:9",
		[MENU_VIDEO_MODE_FULLSCREEN] = "全屏",
		[MENU_VIDEO_MODE_FULLSCREEN_CLIPPED] = "全屏裁剪",
		[MENU_VIDEO_ENGINE_APPROX] = "接近軟件顯示",
		[MENU_VIDEO_ENGINE_ACCUR] = "精確軟件顯示",
		[MENU_VIDEO_ENGINE_ACCEL] = "PSP硬件加速",
		[MENU_VIDEO_ENGINE_ACCEL_ACCUR] = "PSP硬件加速+精確軟件顯示",
		[MENU_VIDEO_ENGINE_ACCEL_APPROX] = "PSP硬件加速+接近軟件顯示",
		[MENU_VIDEO_SLIMITVALUE_AUTO] = "自動(檢測PAL/NTSC)",
		[MENU_VIDEO_FSKIP_MODE_AUTO] = "低於%d時自動更改",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_AUTO] = "   低於設定値時自動更改",
		[MENU_VIDEO_FSKIP_CHANGEAUTO_FIXED] = "   固定",

		[MENU_STATUS_VIDEO_SCRCALIB] = "十\字鍵 : 畫面位置  " SJIS_STAR "  搖杆 : 畫面尺寸  " SJIS_STAR "  " SJIS_TRIANGLE " 默認  " SJIS_STAR "  %s 退出",

		// SOUND OPTIONS
		[MENU_ICONS_SOUND] = "音頻",
		[MENU_ICONS_SOUND_MODE] = "音頻模式",
		[MENU_ICONS_SOUND_MODE_HELP] = "關閉聲音是最快的，\n但是某些遊戲也許無法運行",
		[MENU_ICONS_SOUND_FREQ] = "聲音頻率",
		[MENU_ICONS_SOUND_FREQ_HELP] = "越低越快，越高音質越好。",
		[MENU_ICONS_SOUND_APURATIO] = "APU周期比率",
		[MENU_ICONS_SOUND_APURATIO_HELP] = "高級用戸知道這是幹什麼用的。",
		// MISC OPTIONS
		[MENU_ICONS_MISC] = "其他",
		[MENU_ICONS_MISC_FILEVIEWER] = "査看文件",
		[MENU_ICONS_MISC_FILEVIEWER_HELP] = "簡易文件査看器",
		[MENU_ICONS_MISC_PSPCLOCK] = "PSP CPU速率",
		[MENU_ICONS_MISC_PSPCLOCK_HELP] = "222MHz以上速度穩定，但是電池消\n耗會更快。",
		[MENU_ICONS_MISC_HACKDEBUG] = "Hack/debug菜單",
		[MENU_ICONS_MISC_HACKDEBUG_HELP] = "高級用戸使用。\n針對速度調整顯示。",
		[MENU_ICONS_MISC_SNAPSHOT] = "截圖",
		[MENU_ICONS_MISC_SNAPSHOT_HELP] = "保存当前截圖作為瀏覽圖。",
		[MENU_ICONS_MISC_SWAPBG] = "背景圖片",
		[MENU_ICONS_MISC_SWAPBG_HELP] = "選擇DATA/logo.zip中的背景圖。",
		[MENU_ICONS_MISC_BGMUSIC] = "背景音樂",
		[MENU_ICONS_MISC_BGMUSIC_HELP] = "背景音樂需要CPU在300MHz以上，\n音樂文件在DATA/music.zip，\n只支持SPC格式。",
		[MENU_ICONS_MISC_BGFX] = "背景動畫",
		[MENU_ICONS_MISC_BGFX_HELP] = "PS2DEV spline sample的動畫。",
		[MENU_ICONS_MISC_PADBEEP] = "按鍵音",
		[MENU_ICONS_MISC_PADBEEP_HELP] = "移動光標時的按鍵聲音。",
		[MENU_ICONS_MISC_AUTOSTART] = "自動讀取上次遊戲",
		[MENU_ICONS_MISC_AUTOSTART_HELP] = "設置為「是」将在運行模擬器后自\n動讀取上一次的遊戲。",
		[MENU_ICONS_MISC_OSK] = "OSK",
		[MENU_ICONS_MISC_OSK_HELP] = "OSK是畫面上的鍵盤。\nDanzeff OSK可在PSP輸入字母。\nSCE官方OSK可在PSP/PSV輸入日文。",

		[MENU_MUSIC_SWAPBG_NODATA] = "沒有數據",
		[MENU_MISC_SWAPBG_RAND] = "   隨機",

		[MENU_MISC_OSK_DANZEFF] = "Danzeff",
		[MENU_MISC_OSK_OFFICIAL] = "官方",

		[MENU_STATUS_MISC_HACKDEBUG] = "%s 主菜單   ",
		[MENU_STATUS_MISC_HACKDEBUG_FUNC] = "%s 確定     " SJIS_STAR "    %s 主菜單   ",
		[MENU_STATUS_MISC_HACKDEBUG_0] = SJIS_STAR "    " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",

		[MENU_STATUS_MISC_HACKDEBUG_HELP_0] = SJIS_STAR "      " SJIS_TRIANGLE " 幇助       " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_1] = SJIS_STAR "     " SJIS_TRIANGLE "   幇助      " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_2] = SJIS_STAR "    " SJIS_TRIANGLE "     幇助     " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",
		[MENU_STATUS_MISC_HACKDEBUG_HELP_3] = SJIS_STAR "   " SJIS_TRIANGLE "       幇助    " SJIS_STAR "      " SJIS_UP "," SJIS_DOWN " 選擇 " SJIS_LEFT "," SJIS_RIGHT " 更改",

		[MENU_TITLE_MISC_HACKDEBUG] = "[" EMUNAME_VERSION "] - Hack/debug菜單",

		// CHEATS
		[MENU_ICONS_CHEATS] = "金手指",
		[MENU_ICONS_CHEATS_ADDRAW] = "添加RAW代碼",
		[MENU_ICONS_CHEATS_ADDRAW_HELP] = "添加RAW代碼",
		[MENU_ICONS_CHEATS_ADDGG] = "添加Game Genie代碼",
		[MENU_ICONS_CHEATS_ADDGG_HELP] = "添加Game Genie代碼",
		[MENU_ICONS_CHEATS_ADDPAR] = "添加Pro Action Replay代碼",
		[MENU_ICONS_CHEATS_ADDPAR_HELP] = "添加Pro Action Replay代碼",
		[MENU_ICONS_CHEATS_ADDGF] = "添加GoldFinger代碼",
		[MENU_ICONS_CHEATS_ADDGF_HELP] = "添加GoldFinger代碼",
		[MENU_ICONS_CHEATS_DISABLE] = "禁用代碼",
		[MENU_ICONS_CHEATS_DISABLE_HELP] = "禁用代碼",
		[MENU_ICONS_CHEATS_DISABLEALL] = "禁用所有代碼",
		[MENU_ICONS_CHEATS_DISABLEALL_HELP] = "禁用所有代碼",
		[MENU_ICONS_CHEATS_ENABLE] = "使用代碼",
		[MENU_ICONS_CHEATS_ENABLE_HELP] = "使用代碼",
		[MENU_ICONS_CHEATS_ENABLEALL] = "使用所有代碼",
		[MENU_ICONS_CHEATS_ENABLEALL_HELP] = "使用所有代碼",
		[MENU_ICONS_CHEATS_REMOVE] = "刪除代碼",
		[MENU_ICONS_CHEATS_REMOVE_HELP] = "刪除代碼",
		[MENU_ICONS_CHEATS_REMOVEALL] = "刪除所有代碼",
		[MENU_ICONS_CHEATS_REMOVEALL_HELP] = "刪除所有代碼",
		// ABOUT
		[MENU_ICONS_ABOUT] = "關於",
		[MENU_ICONS_ABOUT_CREDITS] = "開發人員",
		[MENU_ICONS_ABOUT_VERSION] = "版本信息",

		[MENU_ABOUT_VERSION_TIMESTAMP] = "創建日期 %s",
		[MENU_ABOUT_VERSION_GCCVER] = "GCC版本 %s",

		//Others
		// Adhoc
		[ADHOC_CONNECTING] = "Connecting...\n",
		[ADHOC_SELECTORRETURN] = "Select a server to connect to, or triangle to return",
		[ADHOC_WAITING] = "Waiting for %s to accept the connection\nTo cancel press O\n",
		[ADHOC_REQUESTED] = "%s has requested a connection\nTo accept the connection press X, to cancel press O\n",
		[ADHOC_CONNECTED] = "Connected",
		[ADHOC_STATE] = "  connection state %d of 1\n",
		[ADHOC_UNKNOWNCOMMAND] = "Unknown command %02X !",
		[ADHOC_SYNCLOST_SERVER] = "SERVER Lost sync : resync!!!",
		[ADHOC_SYNCLOST_CLIENT] = "CLIENT Lost sync : resync!!!",
		[ADHOC_CLOSING] = "closing connection",
		[ADHOC_DRIVERLOAD_ERR] = "Net driver load error",
		[ADHOC_INIT_ERR] = "Issue with init adhoc game\n",
		[ADHOC_LOST_CONNECTION] = "Lost connection!",
		[ADHOC_CORRUPTED_PKT] = "corrupted pkt",
		[ADHOC_STATE_SIZE] = "state size : %d",
		[ADHOC_FILE_ERR_RECEIVING] = "file error while receiving state!",
		[ADHOC_FILE_ERR_SENDING] = "file error while sending state!",
		[ADHOC_STILL] = "still : %d",
		[ADHOC_WAITING_OTHER] = "Waiting for other player\n\nPress " SJIS_TRIANGLE " to close connection and quit netplay\n",
		[ADHOC_NETWORKERR_1] = "network error 1",
		[ADHOC_CANNOTFIND] = "沒有即時存档!",
		[ADHOC_FLUSHING] = "flushing network, please wait a few seconds",
		// LOAD/SAVE
		[LOADSAVE_AUTOSAVETIMER] = "自動保存中...",
		[LOADSAVE_EXPORTS9XSTATE] = "發現ShadowSneS文件",
		// VIDEO
		[VIDEO_ENGINE_APPROX] = "Simple mode : accurate software",
		[VIDEO_ENGINE_ACCUR] = "Simple mode : approx. software",
		[VIDEO_ENGINE_ACCEL] = "Simple mode : PSP accelerated",
		[VIDEO_ENGINE_ACCEL_ACCUR] = "Mixed modes : PSP accelerated + accurate software",
		[VIDEO_ENGINE_ACCEL_APPROX] = "Mixed modes : PSP accelerated + approx. software",
		[VIDEO_FSKIP_AUTO] = "跳幀: 自動",
		[VIDEO_FSKIP_MANUAL] = "跳幀: %d",
		// Scroll Message
		[SCROLL_TITLE] = "   ,   移動 -  ,  快速模式",
		[SCROLL_STATUS_0] = "行 %d/%d  -  頁 %d/%d",
		[SCROLL_STATUS_1] = "   退出,        幇助  ",
		[SCROLL_HELP] = "ShadowSneS - 文件査看器\n\n"
			SJIS_TRIANGLE " Find, then %s Find next, " SJIS_SQUARE " Find previous\n"
			SJIS_UP "," SJIS_DOWN " scroll text, L,R scroll faster\n%s exit\n\n"
			"Last position is keeped if same file is reopened.\nHowever it will be reset if another file is opened.\n\n"
			"Press %s",
		[SCROLL_SEARCHING] = "正在搜索...",
		[SCROLL_STRNOTFOUND] = "String not found!",
		[SCROLL_DISCLAIMER] = "Disclaimer",
		[SCROLL_OSK_DESC] = "Enter String to find",
		//Settings
		[SETTINGS_NOTCOMPLETE] = "!!Settings file not complete!!\n\nProbably coming from a previous version.\n\nNew settings will be set with default values",
		[SETTINGS_NOTFOUND] = "No settings found, using default",
		[SETTINGS_FORCING_DEFAULT] = "Forcing default settings",
		[SETTINGS_IGNORED] = "ini file from a previous incompatible version, ignored!",
		[SETTINGS_FOUND] = "Settings found!\n\n""%s""",
		[SETTINGS_DIFF] = "ini file from a different version.",
		//Others
		[APU_DEBUGGING] = "APU DEBUGGING",
		[BGMUSIC_PLAYING] = "正在播放spc文件...",
		[FOUND_SRAM] = "發現SRAM文件",
		[CANCEL] = "取消",
		[INPUTBOX_OK] = "\n\n      關閉",
#ifdef ME_SOUND
		[BAT_ISLOW] = "Battery is low, saving is now disabled (SRAM,states and settings).\n\nThis window will close in 3 seconds.",
#else
		[BAT_ISLOW] = "Battery is low, saving is now disabled (SRAM,states and settings).\n\nYou can still put your PSP in sleep mode and charge battery later.\n\nThis window will close in 3 seconds.",
#endif
		[CONV_DONE] = "conversion done",
		[ROM_LIED] = "ROM lied about its type! Trying again.",
		[LOADING_ROM] = "正在讀取%dK...",
		[TYPE] = "Type",
		[MODE] = "Mode",
		[COMPANY] = "Company",
#ifdef _BSX_151_
		[SRAM_NOTFOUND] = "The SRAM file wasn't found: BS-X.srm was read instead.",
		[SRAM_BSX_NOTFOUND] = "The SRAM file wasn't found, BS-X.srm wasn't found either.",
#endif
		[CORRUPT] = "Corrupt",
		[ROM_ONLY] = "ROM only",
		[EXTENDING] = "Extending",
		[EXTENDING_TARGET] = "Extending target from %d to %d\n",
		[INIT_OSK] = "正在初始化OSK...",
	},
};

const char **s9xTYL_msg = s9xTYL_msg_ml[MSG_EN];

void psp_msg_init() {
	int msg_lang;

	switch(os9x_language) {
		case PSP_SYSTEMPARAM_LANGUAGE_JAPANESE:
			msg_lang = MSG_JA;
			break;
		case PSP_SYSTEMPARAM_LANGUAGE_CHINESE_SIMPLIFIED:
			msg_lang = MSG_CH;
			break;
		case PSP_SYSTEMPARAM_LANGUAGE_CHINESE_TRADITIONAL:
			msg_lang = MSG_CH;
			break;
		default:
			return;
	}

	s9xTYL_msg = s9xTYL_msg_ml[msg_lang];
}
