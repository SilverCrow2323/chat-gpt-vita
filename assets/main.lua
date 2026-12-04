local C = {
    bg=0xFF0A0805, panel=0xFF1D110A, panel2=0xFF2A1B10,
    accent=0xFFF4D635, white=0xFFFFFCFA, muted=0xFFE2D2C4, green=0xFFA1E05B, shadow=0xFF000000
}
local language = "en"
local languages = {"en","it","es","fr","de","pt"}
local language_names = {en="English",it="Italiano",es="Español",fr="Français",de="Deutsch",pt="Português"}
local translations = {
    en={new_chat="New chat",history="History",settings="Settings",home="Your conversations",subtitle="A native ChatGPT client for PlayStation Vita",welcome="Welcome to ChatGPT Vita",workspace="Your portable workspace for conversations.",next="NEXT MILESTONE",signin="Official ChatGPT account sign-in",secure="Secure connection and streamed responses",local_history="Local conversation history",you="YOU",assistant="CHATGPT",new_message="New message",compose="New conversation",compose_help="Write a message and send it to ChatGPT.",stream_help="Responses stream live over verified HTTPS.",draft="SAVED DRAFT",no_history="No saved conversations yet.",account="Account",connected="Connected (temporary session)",not_connected="Not connected",language="Language",notifications="Completion notifications",enabled="On",disabled="Off",signin_help="Official SIWC login - no API key",tokens_ram="Tokens stay in memory; restart requires sign-in.",signin_started="Opening official ChatGPT sign-in in the browser.",signin_error="Could not start sign-in. Check Wi-Fi and storage.",already_connected="ChatGPT account is already connected.",signed_out="Local session cleared. Server-side token revocation is not implemented.",language_changed="Language changed to ",notifications_changed="Completion notifications ",message_title="Message ChatGPT",cancelled="Message composition cancelled",empty="Empty message not sent",send_failed="Send failed: ",draft_saved=" (draft saved)",history_saved="Response completed and saved to local history.",settings_hint="UP/DOWN to select, CROSS to change",sign_in_option="Connect / disconnect account"},
    it={new_chat="Nuova chat",history="Cronologia",settings="Impostazioni",home="Le tue conversazioni",subtitle="Client ChatGPT nativo per PlayStation Vita",welcome="Benvenuto in ChatGPT Vita",workspace="Il tuo spazio portatile per le conversazioni.",next="PROSSIMI PASSI",signin="Accesso ufficiale all'account ChatGPT",secure="Connessione sicura e risposte in streaming",local_history="Cronologia locale",you="TU",assistant="CHATGPT",new_message="Nuovo messaggio",compose="Nuova conversazione",compose_help="Scrivi un messaggio e invialo a ChatGPT.",stream_help="Risposte in streaming tramite HTTPS verificato.",draft="BOZZA SALVATA",no_history="Nessuna conversazione salvata.",account="Account",connected="Connesso (sessione temporanea)",not_connected="Non connesso",language="Lingua",notifications="Notifiche di completamento",enabled="Attive",disabled="Disattive",signin_help="Accesso SIWC ufficiale - nessuna API key",tokens_ram="Token solo in memoria; dopo il riavvio serve un nuovo accesso.",signin_started="Apertura dell'accesso ChatGPT nel browser.",signin_error="Impossibile avviare l'accesso. Controlla Wi-Fi e memoria.",already_connected="Account ChatGPT già connesso.",signed_out="Sessione locale cancellata. Revoca remota non implementata.",language_changed="Lingua impostata: ",notifications_changed="Notifiche di completamento ",message_title="Messaggio per ChatGPT",cancelled="Composizione annullata",empty="Messaggio vuoto non inviato",send_failed="Invio non riuscito: ",draft_saved=" (bozza salvata)",history_saved="Risposta completata e salvata nella cronologia.",settings_hint="SU/GIÙ per selezionare, CROSS per modificare",sign_in_option="Collega / scollega account"},
    es={new_chat="Nuevo chat",history="Historial",settings="Ajustes",home="Tus conversaciones",subtitle="Cliente nativo de ChatGPT para PlayStation Vita",welcome="Bienvenido a ChatGPT Vita",workspace="Tu espacio portátil para conversar.",next="PRÓXIMOS PASOS",signin="Acceso oficial a ChatGPT",secure="Conexión segura y respuestas en streaming",local_history="Historial local",you="TÚ",assistant="CHATGPT",new_message="CROSS: nuevo mensaje",compose="Nueva conversación",compose_help="Escribe un mensaje y envíalo a ChatGPT.",stream_help="Respuestas en streaming mediante HTTPS seguro.",draft="BORRADOR GUARDADO",no_history="Todavía no hay conversaciones guardadas.",account="Cuenta",connected="Conectada (sesión temporal)",not_connected="Desconectada",language="Idioma",notifications="Notificaciones al terminar",enabled="Activadas",disabled="Desactivadas",signin_help="Inicio oficial SIWC - sin clave API",tokens_ram="Los tokens quedan en memoria; inicia sesión tras reiniciar.",signin_started="Abriendo el acceso de ChatGPT en el navegador.",signin_error="No se pudo iniciar sesión. Comprueba Wi-Fi y almacenamiento.",already_connected="La cuenta de ChatGPT ya está conectada.",signed_out="Sesión local borrada. Revocación remota no implementada.",language_changed="Idioma cambiado a ",notifications_changed="Notificaciones ",message_title="Mensaje para ChatGPT",cancelled="Composición cancelada",empty="No se envió un mensaje vacío",send_failed="Error de envío: ",draft_saved=" (borrador guardado)",history_saved="Respuesta completada y guardada en el historial.",settings_hint="ARRIBA/ABAJO para elegir, CROSS para cambiar",sign_in_option="Conectar / desconectar cuenta"},
    fr={new_chat="Nouvelle discussion",history="Historique",settings="Paramètres",home="Vos conversations",subtitle="Client ChatGPT natif pour PlayStation Vita",welcome="Bienvenue dans ChatGPT Vita",workspace="Votre espace portable de conversation.",next="PROCHAINES ÉTAPES",signin="Connexion officielle à ChatGPT",secure="Connexion sécurisée et réponses en flux",local_history="Historique local",you="VOUS",assistant="CHATGPT",new_message="Nouveau message",compose="Nouvelle conversation",compose_help="Écrivez un message et envoyez-le à ChatGPT.",stream_help="Réponses en flux via HTTPS vérifié.",draft="BROUILLON ENREGISTRÉ",no_history="Aucune conversation enregistrée.",account="Compte",connected="Connecté (session temporaire)",not_connected="Non connecté",language="Langue",notifications="Notifications de fin",enabled="Activées",disabled="Désactivées",signin_help="Connexion SIWC officielle - sans clé API",tokens_ram="Jetons en mémoire ; reconnectez-vous après redémarrage.",signin_started="Ouverture de la connexion ChatGPT dans le navigateur.",signin_error="Connexion impossible. Vérifiez le Wi-Fi et le stockage.",already_connected="Compte ChatGPT déjà connecté.",signed_out="Session locale effacée. Révocation serveur non implémentée.",language_changed="Langue définie : ",notifications_changed="Notifications ",message_title="Message pour ChatGPT",cancelled="Composition annulée",empty="Message vide non envoyé",send_failed="Échec de l'envoi : ",draft_saved=" (brouillon enregistré)",history_saved="Réponse terminée et enregistrée dans l'historique.",settings_hint="HAUT/BAS pour choisir, CROSS pour modifier",sign_in_option="Connecter / déconnecter le compte"},
    pt={new_chat="Novo chat",history="Histórico",settings="Configurações",home="Suas conversas",subtitle="Cliente nativo do ChatGPT para PlayStation Vita",welcome="Bem-vindo ao ChatGPT Vita",workspace="Seu espaço portátil para conversas.",next="PRÓXIMAS ETAPAS",signin="Login oficial da conta ChatGPT",secure="Conexão segura e respostas em streaming",local_history="Histórico local",you="VOCÊ",assistant="CHATGPT",new_message="Nova mensagem",compose="Nova conversa",compose_help="Escreva uma mensagem e envie para o ChatGPT.",stream_help="Respostas em streaming por HTTPS verificado.",draft="RASCUNHO SALVO",no_history="Nenhuma conversa salva ainda.",account="Conta",connected="Conectada (sessão temporária)",not_connected="Não conectada",language="Idioma",notifications="Notificações de conclusão",enabled="Ativadas",disabled="Desativadas",signin_help="Login SIWC oficial - sem chave de API",tokens_ram="Tokens ficam na memória; entre novamente após reiniciar.",signin_started="Abrindo o login do ChatGPT no navegador.",signin_error="Não foi possível iniciar. Verifique Wi-Fi e armazenamento.",already_connected="A conta ChatGPT já está conectada.",signed_out="Sessão local limpa. Revogação remota não implementada.",language_changed="Idioma alterado para ",notifications_changed="Notificações de conclusão ",message_title="Mensagem para ChatGPT",cancelled="Composição cancelada",empty="Mensagem vazia não enviada",send_failed="Falha ao enviar: ",draft_saved=" (rascunho salvo)",history_saved="Resposta concluída e salva no histórico.",settings_hint="CIMA/BAIXO para escolher, CROSS para alterar",sign_in_option="Conectar / desconectar conta"},
    de={new_chat="Neuer Chat",history="Verlauf",settings="Einstellungen",home="Deine Unterhaltungen",subtitle="Nativer ChatGPT-Client für PlayStation Vita",welcome="Willkommen bei ChatGPT Vita",workspace="Dein mobiler Ort für Unterhaltungen.",next="NÄCHSTE SCHRITTE",signin="Offizielle ChatGPT-Anmeldung",secure="Sichere Verbindung und Streaming-Antworten",local_history="Lokaler Verlauf",you="DU",assistant="CHATGPT",new_message="Neue Nachricht",compose="Neue Unterhaltung",compose_help="Schreibe eine Nachricht und sende sie an ChatGPT.",stream_help="Antworten live über verifiziertes HTTPS.",draft="ENTWURF GESPEICHERT",no_history="Noch keine Unterhaltungen gespeichert.",account="Konto",connected="Verbunden (temporäre Sitzung)",not_connected="Nicht verbunden",language="Sprache",notifications="Abschlussbenachrichtigungen",enabled="Ein",disabled="Aus",signin_help="Offizielle SIWC-Anmeldung - kein API-Schlüssel",tokens_ram="Tokens bleiben im RAM; nach Neustart erneut anmelden.",signin_started="ChatGPT-Anmeldung wird im Browser geöffnet.",signin_error="Anmeldung nicht möglich. WLAN und Speicher prüfen.",already_connected="ChatGPT-Konto ist bereits verbunden.",signed_out="Lokale Sitzung gelöscht. Server-Widerruf nicht implementiert.",language_changed="Sprache geändert: ",notifications_changed="Benachrichtigungen ",message_title="Nachricht an ChatGPT",cancelled="Eingabe abgebrochen",empty="Leere Nachricht nicht gesendet",send_failed="Senden fehlgeschlagen: ",draft_saved=" (Entwurf gespeichert)",history_saved="Antwort abgeschlossen und im Verlauf gespeichert.",settings_hint="OBEN/UNTEN wählen, CROSS ändern",sign_in_option="Konto verbinden / trennen"}
}
local language_file = io.open("ux0:data/ChatGPTVita/language.txt", "rb")
if language_file then
    local saved = language_file:read("*a") or ""
    language_file:close()
    if translations[saved] then language = saved end
end
local notifications_enabled = true
local notification_file = io.open("ux0:data/ChatGPTVita/notifications.txt", "rb")
if notification_file then
    notifications_enabled = (notification_file:read("*a") or "1") ~= "0"
    notification_file:close()
end
vita.set_notifications(notifications_enabled)
local function T(key)
    local current = translations[language] or translations.en
    return current[key] or translations.en[key] or key
end
local function save_setting(path, value)
    local f = io.open(path, "wb")
    if f then f:write(value); f:close() end
end
UI={}
local latest_draft = ""
local latest_prompt = ""
local latest_response = ""
local conversation_context = ""
local history_preview = ""
local history_file = io.open("ux0:data/ChatGPTVita/history.txt", "rb")
if history_file then
    local size = history_file:seek("end") or 0
    history_file:seek("set", math.max(0, size - 1200))
    history_preview = history_file:read("*a") or ""
    history_file:close()
    local first_record = history_preview:find("USER\n", 1, true)
    if first_record then history_preview = string.sub(history_preview, first_record) end
end

local function draw_wrapped(x,y,content,color,max_lines)
    local remaining = content or ""
    for line = 1,max_lines do
        if remaining == "" then break end
        local cut = math.min(70, #remaining)
        local newline = remaining:find("\n", 1, true)
        local explicit_newline = newline and newline <= cut
        if explicit_newline then cut = newline - 1 end
        while cut > 1 and cut < #remaining do
            local b = string.byte(remaining, cut + 1)
            if b and b >= 128 and b < 192 then cut = cut - 1 else break end
        end
        local part = string.sub(remaining, 1, cut)
        if cut < #remaining then
            local space = part:match(".*()%s")
            if space and space > 25 then
                part = string.sub(part, 1, space - 1)
                cut = space
            end
        end
        vita.text(x + 1, y + (line - 1) * 19 + 1, 0.64, C.shadow, part)
        vita.text(x, y + (line - 1) * 19, 0.64, color, part)
        remaining = string.sub(remaining, cut + 1)
        if explicit_newline then remaining = string.sub(remaining, 2) end
        remaining = remaining:gsub("^%s+", "")
    end
end
local function rect(x,y,w,h,c) vita.rect(x,y,w,h,c) end
local function text(x,y,s,c,v) vita.text(x+1,y+1,s,C.shadow,v); vita.text(x,y,s,c,v) end
local function sidebar(selected)
    rect(0,0,250,544,C.panel)
    text(28,48,1.15,C.white,"CHATGPT")
    text(28,76,0.78,C.accent,"VITA")
    rect(22,104,206,2,C.panel2)
    local entries={T("new_chat"),T("history"),T("settings")}
    for i,label in ipairs(entries) do
        local y=132+(i-1)*58
        if selected==i-1 then rect(14,y-25,220,42,C.panel2); rect(14,y-25,4,42,C.accent) end
        text(34,y,0.92,selected==i-1 and C.white or C.muted,label)
    end
    rect(22,472,206,1,C.panel2)
    text(24,506,0.70,C.muted,"PS VITA  |  3.65 ENSO")
end
function UI.new_chat()
    latest_prompt = ""
    latest_response = ""
    latest_draft = ""
    conversation_context = ""
end

function UI.action(screen,selected)
    if screen == 3 then
        if selected == 0 then
            local index = 1
            for i,name in ipairs(languages) do if name == language then index = i end end
            index = (index % #languages) + 1
            language = languages[index]
            save_setting("ux0:data/ChatGPTVita/language.txt", language)
            return T("language_changed") .. language_names[language]
        elseif selected == 1 then
            if vita.authenticated() then
                vita.sign_out()
                return T("signed_out")
            end
            local result = vita.sign_in()
            if string.find(result, "already") then return T("already_connected") end
            if string.find(result, "Opening") then return T("signin_started") end
            return result
        elseif selected == 2 then
            notifications_enabled = not notifications_enabled
            vita.set_notifications(notifications_enabled)
            save_setting("ux0:data/ChatGPTVita/notifications.txt", notifications_enabled and "1" or "0")
            return T("notifications_changed") .. (notifications_enabled and T("enabled") or T("disabled"))
        end
        return T("settings_hint")
    end
    if screen ~= 1 then return "No action available" end
    local prompt = vita.input(T("message_title"), latest_draft)
    if not prompt then return T("cancelled") end
    if prompt == "" then return T("empty") end
    local answer, err = vita.send_message(prompt, conversation_context)
    if not answer then
        local draft = io.open("ux0:data/ChatGPTVita/drafts.txt", "ab")
        if draft then
            draft:write(os.date("!%Y-%m-%dT%H:%M:%SZ"), "\n", prompt, "\n\n")
            draft:close()
        end
        latest_draft = prompt
        return T("send_failed") .. tostring(err) .. T("draft_saved")
    end
    latest_prompt = prompt
    latest_response = answer
    latest_draft = ""
    local turn_record = "USER\n" .. prompt .. "\nASSISTANT\n" .. answer .. "\n"
    conversation_context = string.sub(conversation_context .. turn_record, -3000)
    local history = io.open("ux0:data/ChatGPTVita/history.txt", "ab")
    if history then
        history:write(turn_record, "\n--------------------\n")
        history:close()
        history_preview = string.sub(history_preview .. turn_record, -1200)
    end
    return T("history_saved")
end
function UI.draw(screen,selected,status)
    rect(0,0,960,544,C.bg); sidebar(screen==3 and 2 or selected)
    local headings={T("home"),T("compose"),T("history"),T("settings")}
    text(292,54,1.18,C.white,headings[screen+1] or headings[1])
    text(292,82,0.76,C.muted,T("subtitle"))
    rect(292,104,628,2,C.panel2)
    rect(292,138,628,300,C.panel)
    if screen==0 then
        text(326,190,1.12,C.white,T("welcome"))
        text(326,230,0.86,C.muted,T("workspace"))
        text(326,286,0.82,C.accent,T("next"))
        text(326,316,0.78,C.muted,T("signin"))
        text(326,342,0.78,C.muted,T("secure"))
        text(326,368,0.78,C.muted,T("local_history"))
    elseif screen==1 then
        if latest_response ~= "" then
            text(326,166,0.72,C.accent,T("you"))
            draw_wrapped(326,188,latest_prompt,C.white,2)
            text(326,234,0.72,C.green,T("assistant"))
            draw_wrapped(326,256,latest_response,C.white,8)
            vita.button(326,408,"cross",C.accent,0.72)
            text(350,420,0.66,C.muted,T("new_message"))
        else
            text(326,190,1.0,C.white,T("compose"))
            vita.button(326,220,"cross",C.accent,0.72)
            text(350,232,0.82,C.muted,T("compose_help"))
            text(326,258,0.82,C.muted,T("stream_help"))
            if latest_draft ~= "" then
                text(326,314,0.76,C.accent,T("draft"))
                draw_wrapped(326,344,latest_draft,C.white,3)
            end
        end
    elseif screen==2 then
        text(326,166,0.82,C.accent,T("local_history"))
        if history_preview ~= "" then
            draw_wrapped(326,194,history_preview,C.white,11)
        else
            text(326,220,0.82,C.muted,T("no_history"))
        end
    else
        text(326,166,0.82,C.accent,T("settings"))
        local account = vita.authenticated() and T("connected") or T("not_connected")
        local options = {
            T("language") .. ": " .. language_names[language],
            T("sign_in_option") .. ": " .. account,
            T("notifications") .. ": " .. (notifications_enabled and T("enabled") or T("disabled"))
        }
        for i,label in ipairs(options) do
            local y = 210 + (i - 1) * 62
            if selected == i - 1 then rect(314,y-25,580,46,C.panel2) end
            text(332,y,0.78,selected == i - 1 and C.white or C.muted,label)
        end
        text(326,400,0.68,C.muted,T("signin_help"))
    end
    rect(292,458,628,54,C.panel)
    text(310,480,0.58,C.accent,status or "")
    vita.button(310,478,"dpad",C.accent,0.72); text(340,490,0.62,C.white,"Move")
    vita.button(408,478,"cross",C.accent,0.72); text(432,490,0.62,C.white,"Open")
    vita.button(492,478,"circle",C.accent,0.72); text(516,490,0.62,C.white,"Back")
    vita.button(630,480,"select",C.accent,0.62); vita.button(690,480,"start",C.accent,0.62); text(750,490,0.62,C.white,"Exit")
end
