import './globals.css'

export const metadata = {
  title: 'Cat Tracker - ESP32 IoT Project',
  description: 'Real-time GPS tracking for your cat using ESP32',
}

export default function RootLayout({ children }) {
  return (
    <html lang="en">
      <body>{children}</body>
    </html>
  )
}
