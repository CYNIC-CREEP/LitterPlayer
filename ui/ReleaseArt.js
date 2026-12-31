.pragma library

// Fixed and articulated parts, in a 24 x 24 optical grid.
function stroke(d,w) {
    return '<path fill="none" stroke="white" stroke-linecap="round" stroke-linejoin="round" d="'+d+'" stroke-width="'+w+'"/>'
}
function fill(d) {
    return '<path fill="white" fill-rule="evenodd" d="'+d+'"/>'
}
function circle(x,y,r) {
    return 'M'+(x-r)+' '+y+'a'+r+' '+r+' 0 1 0 '+2*r+' 0a'+r+' '+r+' 0 1 0 '+(-2*r)+' 0Z'
}

function svg(layers) {
    return "data:image/svg+xml;utf8,"+encodeURIComponent('<svg width="144" height="144" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">'+layers+'</svg>')
}

function parts(icon) {
    const rim=circle(12,12,9.85)
    const camera="M5 6.55H6.2Q7.1 6.55 7.55 5.55L8 4.6Q8.5 3.45 10 3.45h4q1.55 0 2 1.15l.45.95q.45 1 1.35 1H19q3 0 3 3v7.6q0 3.2-3.2 3.2H5.2Q2 20.35 2 17.15v-7.6q0-3 3-3Z"
    const slot="M5.4 7.8a1 1 0 0 0 0 2h2.3a1 1 0 0 0 0-2Zm6 0a1 1 0 0 0 0 2h7.2a1 1 0 0 0 0-2ZM5.4 12a1 1 0 0 0 0 2h7.2a1 1 0 0 0 0-2Zm11 0a1 1 0 0 0 0 2h2.2a1 1 0 0 0 0-2Z"
    const flap="M2 9V6q0-3 3-3h14q3 0 3 3v3Z"
    const film="M2 9.6h20V17q0 4-4 4H6q-4 0-4-4Z"
    const tri="M10 13.1q0-1.5 1.3-.8l4.1 2.33q1.16.7 0 1.4l-4.1 2.36q-1.3.7-1.3-.8Z"
    const tab="M2 8.3V6.6Q2 3 5.4 3H9q1.1 0 1.98.98l1.1 1.18Q12.8 6 14 6h4.55q2.33 0 3.01 2.05Q20.62 7.5 19 7.5H5q-2 0-3 .8Z"
    const front="M2.6 12.5Q2.6 10 5.4 10H18.6Q21.4 10 21.4 12.5V17Q21.4 20.5 18.2 20.5H5.8Q2.6 20.5 2.6 17Z"
    switch(icon) {
    case "history":return [fill(rim+"M10.9 6.9v5.25q0 .65.6 1.02l3.55 2.1a1.05 1.05 0 0 0 1.06-1.81l-3.1-1.85V6.9a1.06 1.06 0 1 0-2.11 0Z"),""]
    case "camera":return [fill(camera+circle(12,13.15,4.65)),fill(circle(12,13.15,2.85))]
    case "tracks":return [fill("M6 2.8h12q4 0 4 4v8q0 3.9-4 3.9h-6.1L7 22q-1 .63-1-.55V18.7q-4 0-4-4v-8q0-3.9 4-3.9Z"+slot),""]
    case "menuSettings":{
        let gear="M10 2Q12 1 14 2l.65 1.8 1.9.8 1.75-.8Q20 4.85 20.9 6.7l-.91 1.68.8 1.87 1.7.68q.36 1.12-.1 3.03l-1.83.65-.8 1.84.87 1.7Q19.6 20 17.8 20.8l-1.65-.9-1.86.75-.67 1.7q-1.65.55-3.4 0l-.65-1.75-1.87-.8-1.65.9Q4.35 19.8 3.4 18l.9-1.68-.8-1.9-1.8-.6q-.4-1.75 0-3.45l1.8-.6.8-1.9-.9-1.7Q4.4 4.4 6.1 3.5l1.72.91 1.87-.8Z"
        return ["",fill(gear+circle(12,12,4.05))]
    }
    case "film":return [stroke(film,1.7)+fill(tri),fill(flap+"M8 3 5 9h2l3-6ZM15 3l-3 6h2l3-6Z")]
    case "folder":return [fill(tab),stroke(front,1.9)]
    }
    return null
}
