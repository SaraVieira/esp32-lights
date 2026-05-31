import { useEffect, useState, useRef } from 'react'
import 'react-beautiful-color/dist/react-beautiful-color.css';
import { ColorPicker, useColorState } from 'react-beautiful-color';
import { Pipette } from 'lucide-react';
import { Button } from "./components/ui/button"

const W = 8;
const H = 8;

function App() {

  const [ state, setState ] = useState(Array.from({ length: H }, () => Array.from({ length: W }, () => "#000")));
  const [ activeAnim, setActiveAnim ] = useState("");
  const [{ colorInput, colorState }, setColor] = useColorState({ type: 'hex', value: '#3b82f6' });

  const wsRef = useRef<WebSocket | null>(null);
  
  useEffect(() => {
    const ws = new WebSocket("ws://192.168.1.249:81");
    wsRef.current = ws;

    ws.onopen = () => {
      console.log("connected");
      ws.send(JSON.stringify({ getState: true }));
    };

    ws.onmessage = (e) => {
      const msg = JSON.parse(e.data);
      if (msg.type === "state" && Array.isArray(msg.leds)) {
        const grid: string[][] = [];
        for (let y = 0; y < H; y++) {
          const row: string[] = [];
          for (let x = 0; x < W; x++) {
            row.push(msg.leds[y * W + x] || "#000000");
          }
          grid.push(row);
        }
        setState(grid);
        setActiveAnim(msg.anim || "");
      }
    };

    return () => ws.close();
  }, []);

  const send = (msg: object) => wsRef.current?.send(JSON.stringify(msg));
  const animations = ["rainbow", "sparkle", "wave", "pulse", "snake"];

  const onClick = (x: number, y: number) => {
    const pixelColor = state[y][x] === colorState.hex ? "#000000" : colorState.hex;
    send({ x, y, color: pixelColor });
    setState(prev => {
      const newState = [...prev];
      newState[y][x] = pixelColor;
      return newState;
    })
  }

  return (
  <div className="w-screen h-screen flex flex-col items-center justify-center gap-4">
    <div className="flex items-center gap-2">
      <Button variant="outline" onClick={() => send({ clear: true })}>clear</Button>
      <Button variant="outline" onClick={() => {
        send({ auto: true });
        send({ getState: true });
      }}>auto</Button>
      <Button variant="outline" size="sm" onClick={() => {
        const i = animations.indexOf(activeAnim);
        const next = animations[(i - 1 + animations.length) % animations.length];
        setActiveAnim(next);
        send({ prevAnim: true });
      }}>◀</Button>
      <Button variant="outline" size="sm" onClick={() => {
        const i = animations.indexOf(activeAnim);
        const next = animations[(i + 1) % animations.length];
        setActiveAnim(next);
        send({ nextAnim: true });
      }}>▶</Button>
    </div>

    <div className="flex items-center gap-1">
      {animations.map((name) => (
        <Button
          key={name}
          variant={activeAnim === name ? "default" : "secondary"}
          size="sm"
          onClick={() => {
            setActiveAnim(name);
            send({ animation: name });
          }}
        >
          {name}
        </Button>
      ))}
    </div>

  <div className="flex items-center gap-2">
      <ColorPicker color={colorInput} onChange={setColor}>
      <ColorPicker.Saturation className="flex-1 mb-3" />
      
      <div className="flex items-center gap-3 p-3 pt-0">
        <ColorPicker.EyeDropper>
          <Pipette />
        </ColorPicker.EyeDropper>
        
        <div className="flex-1 flex flex-col gap-3">
          <ColorPicker.Hue className="h-4" />
        </div>
      </div>
    </ColorPicker>
  </div>
  
  {Array.from({ length: H }).map((_, y) => (
    <div key={y} style={{ display: 'flex' }}>
      {Array.from({ length: W }).map((_, x) => (
        <Button onClick={() => onClick(x, y)} key={x} 
       
        style={{backgroundColor: state[y][x]}} className="w-10 h-10 m-1">

        </Button>
      ))}
    </div>
  ))}
  
  </div>
  )
}

export default App
