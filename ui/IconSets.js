.pragma library
// Masters in a 24 × 24 optical grid. Keep independently moving parts separate.
function path(d,w,opacity) {
    return '<path d="'+d+'" stroke="white" stroke-width="'+(w||1.85)+'" fill="none" stroke-linecap="round" stroke-linejoin="round" opacity="'+(opacity||1)+'"/>'
}
function solid(d,opacity) {
    return '<path d="'+d+'" fill="white" fill-rule="evenodd" opacity="'+(opacity||1)+'"/>'
}
function disc(cx,cy,r,opacity) {
    return '<circle cx="'+cx+'" cy="'+cy+'" r="'+r+'" fill="white" opacity="'+(opacity||1)+'"/>'
}
const tri="M9.4 9Q9.4 7.5 10.8 8.25L16 11.2Q17.3 12 16 12.8L10.8 15.75Q9.4 16.5 9.4 15Z"
const softFolder="M2.25 8.4Q2.25 4 6.45 4H8.4Q10 4 11 5l1.35 1.4H17.6q4.15 0 4.15 4.2v5.1q0 4.5-4.3 4.5H6.6q-4.35 0-4.35-4.5Z"
const repeatA="M3 11a5.9 5.9 0 0 1 5.9-5.9h8.7M15 2.5l2.7 2.6L15 7.8"
const repeatB="M21 13a5.9 5.9 0 0 1-5.9 5.9H6.4M9 21.5l-2.7-2.6L9 16.2"
const eye="M2.3 10.65Q6.25 5.5 12 5.5t9.7 5.15a2.15 2.15 0 0 1 0 2.7Q17.75 18.5 12 18.5t-9.7-5.15a2.15 2.15 0 0 1 0-2.7Z"
const check="M6.8 12.35l3.5 3.35 6.8-7.05"

function parts(style,name) {
    if(style===0) switch(name) {
    case "resume":return [solid(tri),path("M3.05 9.4A9.25 9.25 0 1 1 3.7 16M2.8 5.4v3.4q0 .84.9.84H7.4",1.95)]
    case "queue":return [path(softFolder),solid("M10 10.5q0-1.35 1.3-.7l4.3 2.7q1.15.7 0 1.45l-4.3 2.65Q10 17.3 10 16Z")]
    case "loop":return [path(repeatA,1.95),path(repeatB,1.95)]
    case "screen":return [path(eye),path("M15.15 12a3.15 3.15 0 1 1-6.3 0 3.15 3.15 0 0 1 6.3 0Z")]
    case "windows":return [path("M21.3 12a9.3 9.3 0 1 1-18.6 0 9.3 9.3 0 1 1 18.6 0Z"),path(check,2.1)]
    }
    if(style===1) switch(name) {
    case "resume":return [solid("M12 2A10 10 0 1 1 2 12 10 10 0 0 1 12 2Z "+tri),path("M12 4.6A7.4 7.4 0 0 1 19.4 12",1.6,.3)]
    case "queue":return [solid("M2 9.7Q2 4 6.8 4h2.3c2 0 2.2 2.5 4.7 2.5H17Q22 6.5 22 11l-7.8.2Z",.5),solid("M2 10.2Q2 9 3.4 9h17.2Q22 9 22 10.6v5q0 5-5.1 5H7.1Q2 20.6 2 15.6ZM10 12.3q0-1.25 1.25-.65l3.95 2.5q1 .6 0 1.3L11.25 18Q10 18.55 10 17.25Z")]
    case "loop":return [path("M4 13.4A8.1 8.1 0 0 1 17.2 5.7M20 10.6A8.1 8.1 0 0 1 6.8 18.3",3),solid("M12.9 8.5Q11.4 8.7 12.2 7.4L17.8 2Q19 1 19 2.8v4.6q0 1.1-1.1 1.1ZM11.1 15.5Q12.6 15.3 11.8 16.6L6.2 22Q5 23 5 21.2v-4.6q0-1.1 1.1-1.1Z")]
    case "screen":return [solid(eye+" M16.2 12a4.2 4.2 0 1 1-8.4 0 4.2 4.2 0 1 1 8.4 0"),disc(12,12,2.25)]
    case "windows":return [solid("M12 2.1A9.9 9.9 0 1 0 12 21.9 9.9 9.9 0 1 0 12 2.1Z M6.3 13a1.2 1.2 0 1 1 1.7-1.7l2.4 2.4 5.6-5.8a1.2 1.2 0 1 1 1.7 1.7l-6.4 6.65q-.9.95-1.8 0Z"),""]
    }
    if(style===2) switch(name) {
    case "resume":return [disc(12,12,9.2,.22)+solid(tri),path("M3.2 12A8.8 8.8 0 1 1 12 20.8",2.15)+disc(5.75,18.25,1.23)]
    case "queue":return [solid(softFolder,.37)+solid("M3 14V11q0-2.8 3.3-2.8h11q3.2 0 3.2 3.4V13Z",.45),solid("M2.45 14.1q0-3 3.2-3h12.9q3.7 0 3.2 3.4l-.4 2.35q-.55 3.7-4.45 3.7H7.2q-4.2 0-4.55-3.8Z")]
    case "loop":return [path("M2.7 12A6.6 6.6 0 0 1 9.3 5.4h9.3M15.6 2.4l3 3-3 3",2.55),path("M21.3 12a6.6 6.6 0 0 1-6.6 6.6H5.4m3 3-3-3 3-3",2.55,.48)]
    case "screen":return [solid(eye,.32),disc(12,12,4.2)+path("M3.4 10.3Q12 1.1 20.6 10.3",1.8)]
    case "windows":return [solid("M3 9.2Q3 3 9.2 3h5.6Q21 3 21 9.2v5.6q0 6.2-6.2 6.2H9.2Q3 21 3 14.8Z",.3),path(check,2.55)]
    }
    if(style===3) switch(name) {
    case "resume":return [path("M4 12a8 8 0 1 1 3 6.3",1.9),path("M12 7.8v4.3l3 1.7M1.8 9.6 4 12.3l2.7-2.7",1.9)]
    case "queue":return [path("M3 6h17.8M3 12h7.6M3 18h7.6",2.15),solid("M14.4 11.8q0-2.2 1.9-1.2l4.8 3.1q1.7 1.1 0 2.3l-4.8 3.1q-1.9 1-1.9-1.15Z")]
    case "loop":return [path("M12 12C9.4 8 8.4 7 6.45 7a5 5 0 0 0 0 10C8.6 17 10.2 14.6 12 12",2.05),path("M12 12c2.6-4 3.6-5 5.55-5a5 5 0 0 1 0 10c-2.15 0-3.75-2.4-5.55-5",2.05)]
    case "screen":return [path("M2.5 9.2Q5.4 14.6 12 14.6t9.5-5.4",2),path("M5.9 13 4 15.6m8-.8v3.1M18.1 13l1.9 2.6",1.9)]
    case "windows":return [path("M8.6 15.4 15.4 8.6M8.6 7.6l2.85-2.9a5.6 5.6 0 0 1 7.9 7.9l-2.9 2.85",2),path("M15.4 16.4l-2.85 2.9a5.6 5.6 0 0 1-7.9-7.9l2.9-2.85",2)]
    }
    return null
}
function url(style,name,tint) {
    let content=parts(style,name).join("").replace(/white/g,tint)
    return "data:image/svg+xml;utf8,"+encodeURIComponent('<svg width="120" height="120" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">'+content+'</svg>')
}
