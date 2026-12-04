local C = {
    bg=0xFF19100C, panel=0xFF25211A, panel2=0xFF302A21,
    accent=0xFF5BA4E0, white=0xFFF4F2EE, muted=0xFFB2AAA0, green=0xFF7BC89B
}
UI={}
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
        text(326,190,1.0,C.white,"New chat")
        text(326,230,0.82,C.muted,"The composer will be enabled after account")
        text(326,258,0.82,C.muted,"authorization and network integration.")
    elseif screen==2 then
        text(326,190,1.0,C.white,"No conversations yet")
        text(326,230,0.82,C.muted,"Local history storage is not implemented yet.")
    else
        text(326,190,1.0,C.white,"Application settings")
        text(326,230,0.82,C.muted,"Language: English (default)")
        text(326,260,0.82,C.muted,"Account: not connected")
        text(326,290,0.82,C.muted,"Network: not initialized")
    end
    rect(292,458,628,54,C.panel)
    text(310,480,0.72,C.muted,status or "")
    text(310,501,0.65,C.green,"UP/DOWN: navigate    CROSS: open    CIRCLE: back")
    text(812,501,0.60,C.muted,"SELECT+START: exit")
end
