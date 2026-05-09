const tempText = document.getElementById("temp");
const humText = document.getElementById("hum");
const warning = document.getElementById("warning");

const minText = document.getElementById("min");
const maxText = document.getElementById("max");
const avgText = document.getElementById("avg");

const ctx = document.getElementById('tempChart');

let labels = [];
let tempData = [];

let minTemp = 999;
let maxTemp = -999;
let sumTemp = 0;
let count = 0;

const chart = new Chart(ctx, {
    type: 'line',

    data: {
        labels: labels,

        datasets: [{
            label: 'Temperature',
            data: tempData,
            borderColor: '#38bdf8',
            backgroundColor: 'rgba(56,189,248,0.2)',
            fill: true,
            tension: 0.4
        }]
    },

    options: {
        responsive: true,

        plugins:{
            legend:{
                labels:{
                    color:'white'
                }
            }
        },

        scales:{
            x:{
                ticks:{color:'white'}
            },
            y:{
                ticks:{color:'white'}
            }
        }
    }
});

async function getData(){

    const response = await fetch("http://IP_ESP32/data");

    const data = await response.json();

    tempText.innerHTML = data.temperature + "°C";
    humText.innerHTML = data.humidity + "%";

    if(data.temperature < minTemp) minTemp = data.temperature;
    if(data.temperature > maxTemp) maxTemp = data.temperature;

    sumTemp += data.temperature;
    count++;

    const avg = (sumTemp / count).toFixed(1);

    minText.innerHTML = minTemp + "°C";
    maxText.innerHTML = maxTemp + "°C";
    avgText.innerHTML = avg + "°C";

    if(data.temperature >= 35){
        warning.innerHTML = "⚠ HIGH TEMPERATURE DETECTED";
    }
    else{
        warning.innerHTML = "✅ SYSTEM RUNNING NORMALLY";
    }

    const time = new Date().toLocaleTimeString();

    labels.push(time);
    tempData.push(data.temperature);

    if(labels.length > 10){
        labels.shift();
        tempData.shift();
    }

    chart.update();
}

setInterval(getData,2000);

getData();