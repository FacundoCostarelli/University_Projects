import customtkinter as ctk  # [ESP] Usaremos CustomTkinter para sliders modernos / [ENG] CustomTkinter is used for modern sliders
from New_Funciones import (abrirArchivo, GraficaVacia, graficarEnTiempoReal, cerrarPrograma, 
                          ajustarAmplitud, aplicarFiltroLowPass, aplicarFiltroHighPass, 
                          aplicarFiltroBandPass, aplicarFiltroBandReject, reiniciarYReproducir, 
                          limpiarFiltros, aplicarDelayFijo)

# [ESP] Función para ajustar el diseño de los sliders en función del tamaño de la ventana
# [ENG] Adjusts the slider layout to the window size
def ajustar_centrado_sliders(event=None):
    ancho_ventana = raiz.winfo_width()
    if ancho_ventana > 1200:
        for columna in sliders_columnas:
            columna.pack_configure(padx=(ancho_ventana - 900) // 8)  # [ESP] Ajuste dinámico del padding en función del tamaño / [ENG] Dynamic padding based on the size
    else:
        for columna in sliders_columnas:
            columna.pack_configure(padx=70)  # [ESP] Incrementamos el padding para mover los sliders hacia la derecha / [ENG] Increase the padding to move the sliders to the right

# [ESP] Función para actualizar los valores y nombres bajo cada slider
# [ENG] Updates the values and names under each slider
def actualizar_valor(label, slider):
    label.configure(text=f"Valor: {slider.get():.1f}")
    label.update_idletasks()  # [ESP] Para hacer la actualización más fluida / [ENG] Makes the update smoother

# [ESP] Crear la ventana principal / [ENG] Create the main window
raiz = ctk.CTk()  # [ESP] Usamos CustomTkinter para una apariencia más moderna / [ENG] CustomTkinter gives a more modern look
raiz.title("Filtro de Audio")
raiz.geometry("1200x800")  # [ESP] Establecemos un tamaño de ventana por defecto / [ENG] Set a default window size
raiz.configure(fg_color="black")  # [ESP] Cambiar el fondo de la ventana principal a negro / [ENG] Set the main window background to black

# [ESP] Guardamos la ventana en una variable global para usarla en el manejo de excepciones
# [ENG] Keep the window in a global variable to use it in exception handling
global global_raiz
global_raiz = raiz

# [ESP] Marco para la gráfica / [ENG] Frame for the plot
frame_grafica = ctk.CTkFrame(raiz, width=600, height=400, fg_color="black")  # [ESP] Fondo negro para la gráfica también / [ENG] Black background for the plot too
frame_grafica.pack(side="top", fill="both", expand=True)  # [ESP] Ocupa la parte superior de la ventana / [ENG] Fills the top part of the window

# [ESP] Crear la gráfica vacía al iniciar / [ENG] Create the empty plot at startup
figura, ax, line = GraficaVacia(frame_grafica)

# [ESP] Marco para los controles de archivo y graficar
# [ENG] Frame for the file and plot controls
frame_controles = ctk.CTkFrame(raiz, fg_color="black")  # [ESP] Fondo negro para los botones de control / [ENG] Black background for the control buttons
frame_controles.pack(side="top", pady=10)

# [ESP] Estilo personalizado para los botones con bordes blancos
# [ENG] Custom button style with white borders
boton_style = {
    "fg_color": "black",  # [ESP] Fondo negro / [ENG] Black background
    "text_color": "white",  # [ESP] Texto blanco / [ENG] White text
    "hover_color": "#1DB954",  # [ESP] Color verde al hacer clic (similar a Spotify) / [ENG] Green on click (similar to Spotify)
    "font": ("Arial", 12),
    "corner_radius": 10,  # [ESP] Bordes redondeados / [ENG] Rounded corners
    "border_color": "white",  # [ESP] Bordes blancos / [ENG] White borders
    "border_width": 2  # [ESP] Grosor del borde / [ENG] Border width
}

# [ESP] Botón para abrir archivo / [ENG] Button to open a file
archivo_button = ctk.CTkButton(frame_controles, text="Abrir archivo", command=lambda: abrirArchivo(figura, ax, line), **boton_style)
archivo_button.pack(side="left", padx=10)

# [ESP] Botón para graficar en tiempo real y reproducir
# [ENG] Button to plot in real time and play
grafica_button = ctk.CTkButton(frame_controles, text="Graficar y Reproducir", command=lambda: graficarEnTiempoReal(figura, ax, line, raiz), **boton_style)
grafica_button.pack(side="left", padx=10)

# [ESP] Botón para reiniciar la reproducción y la gráfica
# [ENG] Button to restart playback and the plot
reiniciar_button = ctk.CTkButton(frame_controles, text="Reiniciar y Reproducir", command=lambda: reiniciarYReproducir(figura, ax, line, raiz), **boton_style)
reiniciar_button.pack(side="left", padx=10)

# [ESP] Botón para cerrar el programa / [ENG] Button to close the program
cerrar_button = ctk.CTkButton(frame_controles, text="Cerrar", command=lambda: cerrarPrograma(raiz), **boton_style)
cerrar_button.pack(side="left", padx=10)

# [ESP] Marco para los filtros y sliders / [ENG] Frame for the filters and sliders
frame_filtros_y_controles = ctk.CTkFrame(raiz, fg_color="black")  # [ESP] Fondo negro para la sección de filtros / [ENG] Black background for the filter section
frame_filtros_y_controles.pack(side="top", pady=10, fill="x")

frame_filtros_botones = ctk.CTkFrame(frame_filtros_y_controles, fg_color="black")  # [ESP] Fondo negro para los botones de filtros / [ENG] Black background for the filter buttons
frame_filtros_botones.pack(side="left", padx=10)

# [ESP] Botones para aplicar diferentes filtros / [ENG] Buttons to apply different filters
low_pass_button = ctk.CTkButton(frame_filtros_botones, text="Filtro Pasa Bajos", command=lambda: aplicarFiltroLowPass(figura, ax, line, cutoff_slider.get()), **boton_style)
low_pass_button.pack(side="top", pady=5)

high_pass_button = ctk.CTkButton(frame_filtros_botones, text="Filtro Pasa Altos", command=lambda: aplicarFiltroHighPass(figura, ax, line, cutoff_slider.get()), **boton_style)
high_pass_button.pack(side="top", pady=5)

band_pass_button = ctk.CTkButton(frame_filtros_botones, text="Filtro Pasa Banda", command=lambda: aplicarFiltroBandPass(figura, ax, line, cutoff_slider.get()), **boton_style)
band_pass_button.pack(side="top", pady=5)

band_reject_button = ctk.CTkButton(frame_filtros_botones, text="Filtro Rechaza Banda", command=lambda: aplicarFiltroBandReject(figura, ax, line, cutoff_slider.get()), **boton_style)
band_reject_button.pack(side="top", pady=5)

limpiar_button = ctk.CTkButton(frame_filtros_botones, text="Limpiar Filtros", command=lambda: limpiarFiltros(figura, ax, line), **boton_style)
limpiar_button.pack(side="top", pady=5)

delay_fijo_button = ctk.CTkButton(frame_filtros_botones, text="Delay", command=lambda: aplicarDelayFijo(figura, ax, line, raiz, delay_slider.get()), **boton_style)
delay_fijo_button.pack(side="top", pady=5)

# [ESP] Sliders modernos con CustomTkinter / [ENG] Modern sliders with CustomTkinter
frame_controles_deslizantes = ctk.CTkFrame(frame_filtros_y_controles, fg_color="black")  # [ESP] Fondo negro para los sliders / [ENG] Black background for the sliders
frame_controles_deslizantes.pack(side="left", padx=10, fill="both")

# [ESP] Dividimos los sliders en columnas / [ENG] Split the sliders into columns
sliders_columnas = [ctk.CTkFrame(frame_controles_deslizantes, fg_color="black") for _ in range(4)]
for columna in sliders_columnas:
    columna.pack(side="left", pady=10, fill="y")

# [ESP] Slider 1: Ajustar Amplitud (con funcionalidad y valor dinámico)
# [ENG] Slider 1: Adjust amplitude (working, with dynamic value)
amplitud_slider = ctk.CTkSlider(sliders_columnas[0], from_=0.1, to=3, orientation="vertical", number_of_steps=29, button_color="#1DB954", button_hover_color="#1DB954")
amplitud_slider.set(1)
amplitud_slider.pack(side="top", pady=5)
amplitud_valor_label = ctk.CTkLabel(sliders_columnas[0], text="Valor: 1.00", font=("Arial", 10), fg_color="black", text_color="white")
amplitud_valor_label.pack(side="top")
ctk.CTkLabel(sliders_columnas[0], text="Ajustar Amplitud", font=("Arial", 10), fg_color="black", text_color="white").pack(side="top")

# [ESP] Actualización en tiempo real al mover el slider
# [ENG] Real-time update when the slider moves
amplitud_slider.bind("<B1-Motion>", lambda event: [ajustarAmplitud(figura, ax, line, amplitud_slider.get()), actualizar_valor(amplitud_valor_label, amplitud_slider)])
amplitud_slider.bind("<ButtonRelease-1>", lambda event: [ajustarAmplitud(figura, ax, line, amplitud_slider.get())])

# [ESP] Slider 2: Frecuencia de Corte (con funcionalidad y valor dinámico)
# [ENG] Slider 2: Cutoff frequency (working, with dynamic value)
cutoff_slider = ctk.CTkSlider(sliders_columnas[1], from_=20, to=20000, orientation="vertical", number_of_steps=1998, button_color="#1DB954", button_hover_color="#1DB954")
cutoff_slider.set(1000)
cutoff_slider.pack(side="top", pady=5)
cutoff_valor_label = ctk.CTkLabel(sliders_columnas[1], text="Valor: 1000", font=("Arial", 10), fg_color="black", text_color="white")
cutoff_valor_label.pack(side="top")
ctk.CTkLabel(sliders_columnas[1], text="Frecuencia de Corte (Hz)", font=("Arial", 10), fg_color="black", text_color="white").pack(side="top")

# [ESP] Actualización en tiempo real del valor del slider
# [ENG] Real-time update of the slider value
cutoff_slider.bind("<B1-Motion>", lambda event: actualizar_valor(cutoff_valor_label, cutoff_slider))

# [ESP] Slider 3: Orden del Filtro (con funcionalidad y valor dinámico)
# [ENG] Slider 3: Filter order (working, with dynamic value)
order_slider = ctk.CTkSlider(sliders_columnas[2], from_=1, to=10, orientation="vertical", number_of_steps=9, button_color="#1DB954", button_hover_color="#1DB954")
order_slider.set(5)
order_slider.pack(side="top", pady=5)
order_valor_label = ctk.CTkLabel(sliders_columnas[2], text="Valor: 5", font=("Arial", 10), fg_color="black", text_color="white")
order_valor_label.pack(side="top")
ctk.CTkLabel(sliders_columnas[2], text="Orden del Filtro", font=("Arial", 10), fg_color="black", text_color="white").pack(side="top")

# [ESP] Actualización en tiempo real del valor del slider
# [ENG] Real-time update of the slider value
order_slider.bind("<B1-Motion>", lambda event: actualizar_valor(order_valor_label, order_slider))

# [ESP] Slider 4: Tiempo de Delay (con funcionalidad y valor dinámico)
# [ENG] Slider 4: Delay time (working, with dynamic value)
delay_slider = ctk.CTkSlider(sliders_columnas[3], from_=0.0, to=1.5, orientation="vertical", number_of_steps=15, button_color="#1DB954", button_hover_color="#1DB954")
delay_slider.set(0.5)
delay_slider.pack(side="top", pady=5)
delay_valor_label = ctk.CTkLabel(sliders_columnas[3], text="Valor: 0.50", font=("Arial", 10), fg_color="black", text_color="white")
delay_valor_label.pack(side="top")
ctk.CTkLabel(sliders_columnas[3], text="Tiempo de Delay (s)", font=("Arial", 10), fg_color="black", text_color="white").pack(side="top")

# [ESP] Actualización en tiempo real del valor del slider
# [ENG] Real-time update of the slider value
delay_slider.bind("<B1-Motion>", lambda event: actualizar_valor(delay_valor_label, delay_slider))

# [ESP] Ajustar el centrado de sliders cuando la ventana cambia de tamaño
# [ENG] Re-center the sliders when the window is resized
raiz.bind("<Configure>", ajustar_centrado_sliders)

# [ESP] Ejecutar la interfaz / [ENG] Run the interface
raiz.mainloop()
