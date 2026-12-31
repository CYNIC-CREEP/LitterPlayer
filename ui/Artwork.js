.pragma library

// 24-unit masters. Separate front and rear planes keep the icons readable on film.
function face(d, c, alpha) {
    return '<path fill="' + c + '" fill-opacity="' + (alpha || 1)
        + '" fill-rule="evenodd" d="' + d + '"/>'
}
function line(d,c,width) {
    return '<path d="' + d + '" fill="none" stroke="' + c + '" stroke-width="' +
        (width || 2) + '" stroke-linecap="round" stroke-linejoin="round"/>'
}
function dot(x,y,r,c) {
    return '<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'"/>'
}
function draw(name,c,a) {
    function stroke(d, w) {return line(d,c,w||1.85)}
    const cone="M3 10q0-1.5 1.5-1.5h2.3l4.6-3.7Q13 3.6 13 5.7v12.6q0 2.1-1.6.9l-4.6-3.7H4.5Q3 15.5 3 14Z"
    switch(name) {
    case "folder":
        return stroke("M2.4 8.7V6.9q0-2.7 2.7-2.7h3.1q1.1 0 1.9.8l1.65 1.7h6.9q2.95 0 2.95 2.9v7.5q0 2.9-2.95 2.9H5.35Q2.4 20 2.4 17.1ZM2.4 10h19.2")
             +face("M3.4 11h17.2v5.8q0 2.2-2.2 2.2H5.6q-2.2 0-2.2-2.2Z",c,.15)
    case "queue":
        return stroke("M3 5.5h18M3 12h8.2M3 18.5h8.2",2.05)+face("M15 11q0-1.75 1.6-.9l5.15 3.4q1.35.95 0 1.9l-5.15 3.45Q15 19.7 15 18Z",a)
    case "pin":case "pinned":{
        const body="M8 3.25h8a1.1 1.1 0 0 1 .65 2l-1.05.8v4.45l2.55 2.65a.95.95 0 0 1-.7 1.6H6.55a.95.95 0 0 1-.7-1.6L8.4 10.5V6.05l-1.05-.8A1.1 1.1 0 0 1 8 3.25Z"
        return face(body,c,name==="pinned"?1:.055)+stroke(body,1.75)+stroke("M12 15v6.25",1.9)
    }
    case "more":return dot(4.9,12,1.72,c)+dot(12,12,1.72,c)+dot(19.1,12,1.72,c)
    case "min":return stroke("M4.6 12h14.8",1.9)
    case "max":return stroke("M8 4.8h8q3.2 0 3.2 3.2v8q0 3.2-3.2 3.2H8q-3.2 0-3.2-3.2V8q0-3.2 3.2-3.2Z")
    case "restore":return stroke("M7.7 5.3Q8 3 10.4 3H18q3 0 3 3v7.6q0 2.4-2.3 2.7M6 7.8h7.2q3 0 3 3V18q0 3-3 3H6q-3 0-3-3v-7.2q0-3 3-3Z")
    case "close":return stroke("M5.5 5.5l13 13M18.5 5.5l-13 13",2)
    case "back":return stroke("M15.2 4.8 8 12l7.2 7.2",2.45)
    case "next":return face("M4.3 6.6Q4.3 4 6.6 5.3l8.9 5.45q1.9 1.25 0 2.5L6.6 18.7Q4.3 20 4.3 17.4Z",c)+stroke("M19 5.9v12.2",2.4)
    case "play":return face("M5.8 5.9Q5.8 2.25 9 4.1l11 6.35q2.4 1.55 0 3.1L9 19.9q-3.2 1.85-3.2-1.8Z",c)
    case "pause":return stroke("M7.9 5.5v13M16.1 5.5v13",4.55)
    case "speaker":return stroke(cone)+stroke("M16.25 8.9q2.1 3.1 0 6.2m3.25-9q4.15 5.9 0 11.8")
    case "muted":return stroke(cone)+stroke("M16.8 9.6l4.8 4.8m0-4.8-4.8 4.8")
    case "full":return stroke("M3.4 9V6a2.6 2.6 0 0 1 2.6-2.6h3m6 0h3A2.6 2.6 0 0 1 20.6 6v3m0 6v3a2.6 2.6 0 0 1-2.6 2.6h-3m-6 0H6A2.6 2.6 0 0 1 3.4 18v-3",2.15)
    case "exit":return stroke("M3 9h4q2 0 2-2V3m6 0v4q0 2 2 2h4M3 15h4q2 0 2 2v4m6 0v-4q0-2 2-2h4",2.15)
    case "history":return stroke("M3.7 8.4a9.1 9.1 0 1 1-.2 7M3.3 4v5h5M12 7v5l3.4 2.1")
    case "resume":return stroke("M3.25 9a9.25 9.25 0 1 1 .2 6.7M3 4.75V9h4.25")+face("M10 8.9q0-1.6 1.5-.8l4.65 3.1q1 .8 0 1.6l-4.65 3.1q-1.5.8-1.5-.8Z",a)
    case "screen":return stroke("M6.1 4h11.8q3.6 0 3.6 3.6v8.8q0 3.6-3.6 3.6H6.1q-3.6 0-3.6-3.6V7.6Q2.5 4 6.1 4ZM9.5 15.4h8")+dot(6.5,15.4,1.18,a)
    case "loop":return stroke("M3 10V9q0-3.5 3.5-3.5h13m-3.2-3.1 3.2 3.1-3.2 3.15M21 14v1q0 3.5-3.5 3.5h-13m3.2 3.1-3.2-3.1 3.2-3.15",2)
    case "camera":return stroke("M2.4 10q0-3 3-3h1.8L9 4h6l1.8 3h1.8q3 0 3 3v7q0 3-3 3H5.4q-3 0-3-3ZM15.6 13.2a3.6 3.6 0 1 1-7.2 0 3.6 3.6 0 1 1 7.2 0Z")
    case "film":case "media":
        return stroke("M6 4.3h12q3.7 0 3.7 3.7v8q0 3.7-3.7 3.7H6q-3.7 0-3.7-3.7V8q0-3.7 3.7-3.7Z")+face("M9.5 9.3q0-1.5 1.3-.8l4.6 2.8q1 .7 0 1.4l-4.6 2.8q-1.3.7-1.3-.8Z",a)
    case "tracks":return stroke("M6 4.4h12q3.6 0 3.6 3.6v8q0 3.6-3.6 3.6H6q-3.6 0-3.6-3.6V8q0-3.6 3.6-3.6ZM6.5 11h2m3.9 0h5.1m-11 4h5m4 0h2")
    case "settings":return stroke("M3 7h2.5m5 0H21M3 17h10.5m5 0H21M10.5 7a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0Zm8 10a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0Z")
    case "keys":return stroke("M5 5h14q3 0 3 3v8q0 3-3 3H5q-3 0-3-3V8q0-3 3-3ZM8 15h8M6 9h.1m3.9 0h.1m3.9 0h.1m3.9 0h.1M6 12h.1m3.9 0h.1m3.9 0h.1m3.9 0h.1",1.7)
    case "about":return stroke("M21.3 12a9.3 9.3 0 1 0-18.6 0 9.3 9.3 0 1 0 18.6 0ZM12 11.3v5.2")+dot(12,7.6,1.18,c)
    case "arrow":return stroke("M6 18 18 6M7.5 6H18v10.5",2)
    case "check":return stroke("M4 12.3 9.5 17.6 20 6.8",2.5)
    case "equalizer":return stroke("M4 9v7M9.3 4v16M14.7 7v11M20 10v5",2.4)
    case "windows":return face("M2 4.6 10.6 3.4V11H2ZM12 3.2 22 1.8V11H12ZM2 12.5H10.6V20.4L2 19.2ZM12 12.5H22V22L12 20.6Z",c)
    default:return ""
    }
}
function url(name,c,a) {
    return "data:image/svg+xml;utf8,"+encodeURIComponent(
        '<svg xmlns="http://www.w3.org/2000/svg" width="72" height="72" viewBox="0 0 24 24">'+draw(name,c,a)+'</svg>')
}
