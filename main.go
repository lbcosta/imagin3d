package main

import rl "github.com/gen2brain/raylib-go/raylib"

const wJanela float32 = 800.0
const hJanela float32 = 450.0
const dJanela float32 = 100.0

func Sphere() {
	z := -dJanela
	eye := rl.NewVector3(0, 0, 0)
	rEsfera := float32(300.0)
	centroEsfera := rl.NewVector3(0, 0, z-(dJanela+rEsfera))
	esfColor := rl.NewColor(255, 0, 0, 255)
	bgColor := rl.NewColor(100, 100, 100, 255)
	nCol := int(wJanela)
	nLin := int(hJanela)

	dx := wJanela / float32(nCol)
	dy := hJanela / float32(nLin)

	for i := 0; i < nLin; i++ {
		for j := 0; j < nCol; j++ {
			x := -wJanela/2.0 + dx/2.0 + float32(j)*dx
			y := hJanela/2.0 - dy/2.0 - float32(i)*dy
			pixel := rl.NewVector3(x, y, z)
			dir := rl.Vector3Subtract(pixel, eye)
			dir = rl.Vector3Normalize(dir)
			oc := rl.Vector3Subtract(eye, centroEsfera)
			a := rl.Vector3DotProduct(dir, dir)
			b := 2.0 * rl.Vector3DotProduct(oc, dir)
			c := rl.Vector3DotProduct(oc, oc) - (rEsfera * rEsfera)
			discriminante := b*b - 4*a*c
			if discriminante > 0 {
				rl.DrawPixel(int32(j), int32(i), esfColor)
			} else {
				rl.DrawPixel(int32(j), int32(i), bgColor)
			}
		}
	}
}

func main() {
	rl.InitWindow(int32(wJanela), int32(hJanela), "raylib [core] example - basic window")
	defer rl.CloseWindow()

	rl.SetTargetFPS(60)

	for !rl.WindowShouldClose() {
		rl.BeginDrawing()

		rl.ClearBackground(rl.RayWhite)
		Sphere()

		rl.EndDrawing()
	}
}
