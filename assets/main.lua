local C = {
    bg=0xFF19100C, panel=0xFF25211A, panel2=0xFF302A21,
    accent=0xFF5BA4E0, white=0xFFF4F2EE, muted=0xFFB2AAA0, green=0xFF7BC89B
}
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
        vita.text(x, y + (line - 1) * 19, 0.64, color, part)
        remaining = string.sub(remaining, cut + 1)
        if explicit_newline then remaining = string.sub(remaining, 2) end
        remaining = remaining:gsub("^%s+", "")
    end
end
local function rect(x,y,w,h,c) vita.rect(x,y,w,h,c) end
local function text(x,y,s,c,v) vita.text(x,y,s,c,v) end
local function sidebar(selected)
    rect(0,0,250,544,C.panel)
    text(28,48,1.15,C.white,"CHATGPT")
    text(28,76,0.78,C.accent,"VITA")
    rect(22,104,206,2,C.panel2)
    local entries={"New chat","History","Settings"}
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
    if screen == 3 then return vita.sign_in() end
    if screen ~= 1 then return "No action available" end
    local prompt = vita.input("Message ChatGPT", latest_draft)
    if not prompt then return "Message composition cancelled" end
    if prompt == "" then return "Empty message not sent" end
    local answer, err = vita.send_message(prompt, conversation_context)
    if not answer then
        local draft = io.open("ux0:data/ChatGPTVita/drafts.txt", "ab")
        if draft then
            draft:write(os.date("!%Y-%m-%dT%H:%M:%SZ"), "\n", prompt, "\n\n")
            draft:close()
        end
        latest_draft = prompt
        return "Send failed: " .. tostring(err) .. " (draft saved)"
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
    return "Response completed and saved to local history."
end
function UI.draw(screen,selected,status)
    rect(0,0,960,544,C.bg); sidebar(selected)
    local headings={"Your conversations","New conversation","Conversation history","Settings"}
    text(292,54,1.18,C.white,headings[screen+1] or headings[1])
    text(292,82,0.76,C.muted,"A native ChatGPT client for PlayStation Vita")
    rect(292,104,628,2,C.panel2)
    rect(292,138,628,300,C.panel)
    if screen==0 then
        text(326,190,1.12,C.white,"Welcome to ChatGPT Vita")
        text(326,230,0.86,C.muted,"Your portable workspace for conversations.")
        text(326,286,0.82,C.accent,"NEXT MILESTONE")
        text(326,316,0.78,C.muted,"Official ChatGPT account sign-in")
        text(326,342,0.78,C.muted,"Secure connection and streamed responses")
        text(326,368,0.78,C.muted,"Local conversation history")
    elseif screen==1 then
        if latest_response ~= "" then
            text(326,166,0.72,C.accent,"YOU")
            draw_wrapped(326,188,latest_prompt,C.white,2)
            text(326,234,0.72,C.green,"CHATGPT")
            draw_wrapped(326,256,latest_response,C.white,8)
            text(326,420,0.66,C.muted,"CROSS: new message")
        else
            text(326,190,1.0,C.white,"New conversation")
            text(326,230,0.82,C.muted,"Press CROSS to write and send a message.")
            text(326,258,0.82,C.muted,"Responses stream live over verified HTTPS.")
            if latest_draft ~= "" then
                text(326,314,0.76,C.accent,"SAVED DRAFT")
                draw_wrapped(326,344,latest_draft,C.white,3)
            end
        end
    elseif screen==2 then
        text(326,166,0.82,C.accent,"LOCAL CONVERSATION HISTORY")
        if history_preview ~= "" then
            draw_wrapped(326,194,history_preview,C.white,11)
        else
            text(326,220,0.82,C.muted,"No saved conversations yet.")
        end
    else
        text(326,190,1.0,C.white,"Application settings")
        text(326,230,0.82,C.muted,"Language: English (default)")
        text(326,260,0.82,C.muted,vita.authenticated() and "Account: connected (temporary session)" or "Account: not connected")
        text(326,290,0.82,C.muted,"Press CROSS to sign in with your ChatGPT account.")
        text(326,320,0.72,C.accent,"Official SIWC login - no API key")
        text(326,350,0.72,C.muted,"Tokens are held in memory only; restart requires sign-in.")
    end
    rect(292,458,628,54,C.panel)
    text(310,480,0.72,C.muted,status or "")
    text(310,501,0.65,C.green,"UP/DOWN: navigate    CROSS: open    CIRCLE: back")
    text(812,501,0.60,C.muted,"SELECT+START: exit")
end
