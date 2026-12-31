.pragma library
.import "IconSets.js" as Sets
.import "ReleaseArt.js" as Silver

// The shader can animate the detail layer or the entire white silhouette.
function line(d,w) {
    return '<path d="'+d+'" stroke="white" stroke-width="'+(w||1.8)+
        '" stroke-linecap="round" stroke-linejoin="round" fill="none"/>'
}
function fill(d) { return '<path fill="white" d="'+d+'"/>' }
function circle(x,y,r) {return '<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="white"/>'}
function url(symbol,moving) {
    const artwork=Silver.parts(symbol)
    if(artwork)return Silver.svg(artwork[moving?1:0])
    const selected=Sets.parts(1,symbol) // B — rounded solids
    let base="", detail=""
    switch(symbol){
    case "settings":
        base=line("M15.35 12a3.35 3.35 0 1 1-6.7 0 3.35 3.35 0 1 1 6.7 0Z")
        detail=line("M10.4 2.5Q12 2.2 13.6 2.5l.8 2.1 2.5 1.45 2.24-.35a10 10 0 0 1 1.6 2.85l-1.42 1.7v3.5l1.42 1.7a10 10 0 0 1-1.6 2.85l-2.24-.35-2.5 1.45-.8 2.1q-1.6.3-3.2 0l-.8-2.1-2.5-1.45-2.24.35a10 10 0 0 1-1.6-2.85l1.42-1.7v-3.5l-1.42-1.7a10 10 0 0 1 1.6-2.85l2.24.35 2.5-1.45Z",1.72)
        break
    case "keys":
        base=line("M5 4.9h14q2.7 0 2.7 2.7v8.8q0 2.7-2.7 2.7H5q-2.7 0-2.7-2.7V7.6Q2.3 4.9 5 4.9Z",1.7)
        for(let i=0;i<4;i++)base+=circle(6+i*4,8.9,1)
        for(let i=0;i<3;i++)base+=circle(8+i*4,12.05,.96)
        detail=line("M8.1 15.35h7.8",1.9)
        break
    case "about":
        base=line("M21.3 12a9.3 9.3 0 1 1-18.6 0 9.3 9.3 0 1 1 18.6 0ZM11.2 11.3H12v5.1",1.85)
        detail=circle(12,7.85,1.23)
        break
    case "queue":
        base=fill("M2 8.3Q2 4 6.8 4h2.3c2 0 2.2 2.2 4.7 2.2H17q3.2 0 4.5 2H3.6q-.9 0-1.6.1Z")
        detail=selected[1]
        break
    case "player":
        base=fill("M6.8 3.7h10.4q5 0 5 5v6.6q0 5-5 5H6.8q-5 0-5-5V8.7q0-5 5-5ZM9.65 9.1v5.8q0 1.55 1.45.74l4.8-2.91q1.18-.73 0-1.46l-4.8-2.91q-1.45-.81-1.45.74Z")
        break
    default:
        if(selected){base=selected[0];detail=selected[1]}
        break
    }
    return "data:image/svg+xml;utf8,"+encodeURIComponent('<svg width="96" height="96" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">'+(moving?detail:base)+'</svg>')
}
