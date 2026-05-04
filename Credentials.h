#ifndef Credentials_h
  #define Credentials_h


/*   neste arquivo:
 *    1. Configure constante QTD_APS abaixo, de acordo com quantas redes Wifi serão inseridas
 *    2. na string strChatId e strBotKey dados do Telegram para envio
 *    3. ssid e ssid_passw dados redes Wifi
 *    4. strStatusApiToken o token gerado p/ server do Garoa ;-)
*/
// ###################### D U M M Y ##########################
  #define QTD_APS 1
/*



*/
class Credentials
{

  public:
    int qtdAps = QTD_APS;

    String strChatId = "???????";           // Numero do Chat (Chat ID)
    String strBotKey = "?????:???????";     // entre aqui o key do bot            

    char ssid[QTD_APS][32] = {"GaroaHackerClube", "Coloque-Aqui-SSID-Seu-Ap"};  // -|_máx 31 caracteres ou aumente : ssid[QTD_APS][32]    
    char ssid_passw[QTD_APS][32] = {"GaroaHackerClube48", "Senha-do-seu-Ap"};   // -| senha Wifi Garoa é pública ;-)

    String strStatusApiToken = "??????";

  private:

};

#endif  