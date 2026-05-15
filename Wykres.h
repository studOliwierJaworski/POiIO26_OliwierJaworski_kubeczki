#pragma once

namespace Wykresy {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace System::Windows::Forms::DataVisualization::Charting;
	using namespace System::IO::Ports;
	using namespace System::Text;

	/// <summary>
	/// Podsumowanie informacji o Wykres
	/// </summary>
	public ref class Wykres : public System::Windows::Forms::Form
	{
	public:
		Wykres(void)
		{
			InitializeComponent();
			init_chart();
			init_serial();
			//
			//TODO: W tym miejscu dodaj kod konstruktora
			//
		}

	protected:
		/// <summary>
		/// Wyczyœæ wszystkie u¿ywane zasoby.
		/// </summary>
		~Wykres()
		{
			if (components)
			{
				delete components;
			}
		}

	private:

		SerialPort^ serial;

		Chart^ chart1;
		ChartArea^ area;
		Series^ series;

		double time = 0;
		int time_span = 120;
		Random^ rand = gcnew Random;
		int val = 0;
	private: System::Windows::Forms::Timer^ timer1;
	private: System::Windows::Forms::NumericUpDown^ numericUpDown1;
	private: System::ComponentModel::IContainer^ components;



#pragma region Windows Form Designer generated code
		/// <summary>
		/// Metoda wymagana do obs³ugi projektanta — nie nale¿y modyfikowaæ
		/// jej zawartoœci w edytorze kodu.
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			this->timer1 = (gcnew System::Windows::Forms::Timer(this->components));
			this->numericUpDown1 = (gcnew System::Windows::Forms::NumericUpDown());
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numericUpDown1))->BeginInit();
			this->SuspendLayout();
			// 
			// timer1
			// 
			this->timer1->Tick += gcnew System::EventHandler(this, &Wykres::timer1_Tick);
			// 
			// numericUpDown1
			// 
			this->numericUpDown1->Location = System::Drawing::Point(12, 12);
			this->numericUpDown1->Name = L"numericUpDown1";
			this->numericUpDown1->Size = System::Drawing::Size(120, 20);
			this->numericUpDown1->TabIndex = 0;
			this->numericUpDown1->ValueChanged += gcnew System::EventHandler(this, &Wykres::numericUpDown1_ValueChanged);
			// 
			// Wykres
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(420, 419);
			this->Controls->Add(this->numericUpDown1);
			this->Name = L"Wykres";
			this->Text = L"Wykres";
			this->Load += gcnew System::EventHandler(this, &Wykres::Wykres_Load);
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numericUpDown1))->EndInit();
			this->ResumeLayout(false);

		}
#pragma endregion

	private: Void init_chart()
	{
		// create chart
		chart1 = gcnew Chart();
		chart1 -> Anchor = AnchorStyles::None;
		chart1 -> Dock = DockStyle::None;
		chart1 -> Location = System::Drawing::Point(12, 12);
		chart1 -> Size = System::Drawing::Size(400, 409);
		this -> Controls -> Add(chart1);
		// create chart area
		area = gcnew ChartArea("MainArea");
		area -> AxisX -> Title = "Czas [s]";
		area -> AxisY -> Title = "Temperatura [oC]";
		area -> AxisX -> LabelStyle -> Format = "0";
		area -> AxisX -> Interval = 5;
		area->AxisY->LabelStyle->Format = "0";
		area->AxisY->Interval = 5;
		chart1 -> ChartAreas -> Add(area);
		// create data series
		series = gcnew Series("Dane");
		series -> ChartType = SeriesChartType::Line;
		series -> Color = Color::Red;
		series -> BorderWidth = 4;
		series -> ChartArea = "MainArea";
		chart1 -> Series -> Add(series);
	}

	private: Void init_serial()
	{
		serial = gcnew SerialPort();
		serial -> PortName = "COM1";
		serial -> BaudRate = 115200;
		serial -> Parity = Parity::None;
		serial -> DataBits = 8;
		serial -> StopBits = StopBits::One;

		serial -> Encoding = Encoding::ASCII;
		serial -> ReadTimeout = 500;
		serial -> WriteTimeout = 500;
	}

	private: Void open_serial()
	{
			   try
			   {
				   if (!serial -> IsOpen)
					   serial -> Open();
			   }
			   catch (Exception^ ex)
			   {
				   MessageBox::Show(ex -> Message);
			   }
			   serial -> DataReceived += gcnew SerialDataReceivedEventHandler(this,&Wykres::serial_DataReceived);
	}


	private: System::Void Wykres_Load(System::Object^ sender, System::EventArgs^ e) {

		open_serial();

		chart1->Series["Dane"]->Points->Clear();

		time = 0;
		val = rand->Next(0, 300);

		series->Points->AddXY(time, val);

		chart1->Invalidate();

		timer1->Enabled = true;
	}
	private: System::Void timer1_Tick(System::Object^ sender, System::EventArgs^ e) {

		serial->WriteLine("M105 T0\n");

		double dt = double(timer1->Interval) / 1000;
		time += dt;

		int d_val = rand->Next(-10, 10);
		val += d_val;

		series->Points->AddXY(time, val);

		if (series->Points->Count > 10 / dt) scaleX(dt);
		if (time - int(time) < dt) scaleY();

		chart1->Invalidate();
	}

	private: Void scaleX(double dt) {

		series->Points->RemoveAt(0);
		area->AxisX->Minimum = time - time_span - dt;
		area->AxisX->Maximum = time + dt;
	}

	
	private: Void scaleY() {

		double min_y = series->Points[0]->YValues[0];
		double max_y = min_y;

		for each (DataPoint ^ p in series->Points)
		{
			double v = p->YValues[0];
			if (v < min_y) min_y = v;
			if (v > max_y) max_y = v;
		}

		double m = (max_y - min_y) * 0.5;
		if (m == 0) m = 1;

		area->AxisY->Minimum = min_y - m;
		area->AxisY->Maximum = max_y + m;

	}

	private: System::Void serial_DataReceived(System::Object^ sender,System::IO::Ports::SerialDataReceivedEventArgs^ e) {
		
		String^ received = serial -> ReadLine();
		this -> Invoke(gcnew Action <String^>(this, &Wykres::update_val),received);
	}

	private: Void update_val(String^ val_str)
	{
		if (val_str -> Length > 22)
		{
			int _id_start = val_str -> IndexOf("T");
			int _id_end = val_str -> IndexOf("/");
			if (_id_start) val_str = val_str -> Substring(_id_start + 2,_id_end - 1);
			int _id = val_str -> IndexOf(".");
			if (_id)
			{
				String^ val_int = val_str -> Substring(0, _id);
				String^ val_dec = val_str -> Substring(_id + 1, 1);
				val_str = val_int + "," + val_dec;
			}
			val_str = val_str -> TrimEnd();
			try {
				val = Convert::ToDouble(val_str);
			}
			catch (...) {
				MessageBox::Show("||" + val_str + "||", "Wykresy",MessageBoxButtons::OK, MessageBoxIcon::Error);
				val = 0;
			}
		}
	}
	private: System::Void numericUpDown1_ValueChanged(System::Object^ sender, System::EventArgs^ e) {

		Decimal tmp = numericUpDown1 -> Value;
		int temp = Convert::ToInt16(tmp);

		if (temp < 280)
		{
			serial -> WriteLine("M104 S" + temp + " \n");
			MessageBox::Show("Ustalono now¹ temperaturê dyszy: " + temp + "stC w " + time + "sekundzie pomiaru", "Wykresy", MessageBoxButtons::OK,MessageBoxIcon::Error);
		}
	}
};
}
