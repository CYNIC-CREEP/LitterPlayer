.pragma library
.import "../ui/ReleaseArt.js" as Selected

// Fixed and articulated parts, in a 24 x 24 optical grid.
function stroke(d,w,alpha) {
    return '<path fill="none" stroke="white" stroke-linecap="round" stroke-linejoin="round" d="'+d+'" stroke-width="'+(w||1.85)+'" opacity="'+(alpha||1)+'"/>'
}
function fill(d,c,alpha) {
    return '<path fill="'+(c||'url(#silk)')+'" fill-rule="evenodd" d="'+d+'" opacity="'+(alpha||1)+'"/>'
}
function circle(x,y,r,c) {
    return 'M'+(x-r)+' '+y+'a'+r+' '+r+' 0 1 0 '+2*r+' 0a'+r+' '+r+' 0 1 0 '+(-2*r)+' 0Z'
}
// Keep the original comparison rendering alongside the white production art.
function softFill(icon) {
    return Selected.parts(icon).map(layer=>layer.replace(/fill="white"/g,'fill="url(#silk)"'))
}
function art(set,icon) {
    const lens=circle(12,13,3.65)
    const hands="M12 6.9v5.3l3.35 2.05"
    const camera="M5 6.55H6.2Q7.1 6.55 7.55 5.55L8 4.6Q8.5 3.45 10 3.45h4q1.55 0 2 1.15l.45.95q.45 1 1.35 1H19q3 0 3 3v7.6q0 3.2-3.2 3.2H5.2Q2 20.35 2 17.15v-7.6q0-3 3-3Z"
    const box="M6.4 4h11.2Q22 4 22 8.4v7.2Q22 20 17.6 20H6.4Q2 20 2 15.6V8.4Q2 4 6.4 4Z"
    const captions="M6 10.8h2.3m3.25 0H18M6 15h6.4m3 0H18"
    const flap="M2 9V6q0-3 3-3h14q3 0 3 3v3Z"
    const film="M2 9.6h20V17q0 4-4 4H6q-4 0-4-4Z"
    const tri="M10 13.1q0-1.5 1.3-.8l4.1 2.33q1.16.7 0 1.4l-4.1 2.36q-1.3.7-1.3-.8Z"
    const tab="M2 17V6.4Q2 3 5.4 3H9q1.1 0 1.98.98l1.1 1.18Q12.8 6 14 6h4.55Q22 6 22 9.35V17Q22 20.5 18.5 20.5h-13Q2 20.5 2 17Z"
    const front="M2 11.8Q2 9 5 9H19Q22 9 22 11.8V17Q22 20.5 18.5 20.5H5.5Q2 20.5 2 17Z"
    if(set===0) switch(icon) {
    case "history":return [stroke("M2.65 4.1v5.05h4.92M3 8.87A9.36 9.36 0 1 1 3.7 16.8"),stroke(hands)]
    case "camera":return [stroke(camera),stroke(lens)]
    case "tracks":return [stroke(box),stroke(captions)]
    case "settings":return [stroke("M2.7 7.4h3.1m5.45 0H21.3M2.7 16.6h10.05m5.45 0h3.1"),stroke(circle(8.55,7.4,2.65)+circle(15.45,16.6,2.65))]
    case "film":return [stroke(film,1.7)+fill(tri),fill(flap+"M8 3 5 9h2l3-6ZM15 3l-3 6h2l3-6Z")]
    case "folder":return [fill(tab,"url(#ice)")+stroke("M3.9 11V9.65Q3.9 7.7 6.1 7.7h11.8q2.2 0 2.2 2",1.35,.9),stroke(front,1.55)+fill(front,"url(#silk)",.29)]
    }
    if(set===1) switch(icon) {
    case "history":
    case "camera":
    case "tracks":return softFill(icon)
    case "settings":return softFill("menuSettings")
    case "film":return [fill(film+tri),fill("M2 8.25V6q0-3 3-3h3L5.1 8.25ZM7.45 8.25 10.4 3h5.05l-3 5.25ZM14.85 8.25l3-5.25H19q3 0 3 3v2.25Z")]
    case "folder":return [fill(tab,"url(#ice)")+fill("M4 12V9.2q0-1.9 2-1.9h12q2 0 2 1.9V12Z","white"),fill(front)+stroke("M4.9 9.3H19",.65,.85)]
    }
    switch(icon) {
    case "history":return [stroke("M2.55 4.1v4.95h4.8M2.9 8.9A9.5 9.5 0 1 1 4.4 18",2.35,.66),fill("M9.2 8.6q0-1.75 1.6-.9l6 3.45q1.45.85 0 1.7l-6 3.45q-1.6.86-1.6-.9Z")]
    case "camera":return [fill("M6 5.2h12q4 0 4 4V17q0 4-4 4H6q-4 0-4-4V9.2q0-4 4-4Z"+circle(12,13,5.3),"url(#ice)")+stroke("M8.9 2.5h6.2",1.95)+fill(circle(18.9,8.6,.95),"white"),stroke(lens,2.25)]
    case "tracks":return [fill(box,"url(#ice)"),stroke("M5.5 9h4.1m3.35 0h5.55M5.5 13h6.9m3.3 0h2.8",1.95)+stroke("M8.5 17h7",1.45,.55)]
    case "settings":return [stroke("M3 4.2v15.6M12 4.2v15.6M21 4.2v15.6",2.15,.55),fill(circle(3,14.6,2.75)+circle(12,8,2.75)+circle(21,14.6,2.75))]
    case "film":return [fill("M5 10V5q0-3 3-3h8q3 0 3 3v5Z","url(#ice)")+fill("M3 12V8q0-3 3-3h12q3 0 3 3v4Z","#c7ceda"),fill("M5.4 8h13.2q3.9 0 3.9 3.9v5.35q0 3.9-3.9 3.9H5.4q-3.9 0-3.9-3.9v-5.35Q1.5 8 5.4 8ZM9.75 11.92q0-1.42 1.4-.67l4.55 2.56q1.32.78 0 1.56l-4.55 2.56q-1.4.72-1.4-.7Z")]
    case "folder":return [fill("M1.6 17V6q0-3.1 3.3-3.1H9q.9 0 1.64.85L12 5.2Q12.7 6 14 6h3q3 0 3 3v8Z","url(#ice)")+fill("M3.5 14V9.8q0-2 2-2h12q2 0 2 2V14Z","white"),fill("M1.6 17.2 4 12q.8-1.9 3-1.9h13.9q3 0 1.93 2.75l-2 5.5q-.85 2.3-3.85 2.3H4.65q-3.62 0-3.05-3.45Z")]
    }
}
function url(group,icon) {
    let parts=art(group,icon)
    const defs='<defs><linearGradient id="silk" x1="0%" y1="0%" x2="28%" y2="100%"><stop stop-color="white"/><stop offset="0.42" stop-color="#f4f6ff"/><stop offset="1" stop-color="#adb5c5"/></linearGradient><linearGradient id="ice" x1="0%" y1="0%" x2="20%" y2="100%"><stop stop-color="#b3c0d2"/><stop offset=".55" stop-color="#636e81"/><stop offset="1" stop-color="#454959"/></linearGradient></defs>'
    return Selected.svg(defs+parts.join(""))
}
