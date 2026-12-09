# Pico W Pico W lämpö- ja kosteusmittari tuuletuksen aktivoinnilla
LAB AMK:n IoT:in ja sulautettujen järjestelmien kurssimoduulin lopputehtävään tehty sovellus, joka mittaa ilmankosteutta ja lämpötilaa.

## 1. Mitä laite tekee

Laite mittaa lämpötilaa ja ilmankosteutta DHT22-anturilla ja lämpöä DS18B20-anturilla. 
Se laskee DHT22 mittauksista keskiarvon. Mikäli kynnysraja ylitetään/alitetaan tallentuu mittaustulos ja viiden mittauksen kerryttyä lähettää DHT22 mittaukset Wi-Fi-verkon kautta pilvipalvelimelle (AWS). 
Jos verkko katkeaa, mittaukset jatkuvat edelleen. 
DS18B20-anturin mittauksilla(tasaisempi ja luotettavampi mittaustulos) asettetaan tuulettimen käynnistäminen ja sammuttaminen ja tämä toiminto alkaa sähkökatkoksen jälkeen silloinkin kun NTP aikaa ei jostain syystä ole vielä saatu. 
Lisäksi kriittisten lämpötilarajojen ylitettyä tai alitettua punainen led hälytys. AWS lähetyksen onnistuttua vihreä led vilkkuu.

## 2. Käyttöönotto

Ennen ohjelman asennusta täytetään kaksi asetustiedostoa. Tiedostot sijaitsevat projektin lähdekoodikansiossa.

### 2.1. Wi-Fi-asetukset: `pico_wifi_scan.h`

```c
// Wi-Fi-tunnukset. Vaihda nämä oman verkkosi mukaan.
#define WIFI_SSID     "verkon_nimi"
#define WIFI_PASSWORD "verkon_salasana"
```

### 2.2. AWS-asetukset: `aws_certs.h`

```c
#define AWS_HOST          "aws_host"
#define AWS_PATH          "/measurement/save"
#define AWS_AUTHORIZATION "authorization_avain"
#define AWS_SENSOR_ID     "anturin_tunniste"
#define AWS_SENSOR_NAME   "anturin_nimi"
```

# Pico W -lämpö- ja kosteusmittari tuuletuksen aktivoinnilla: testausraportti

Päiväys: 8.12.2026
Testaaja: Jaana Niittyviita

## 1. Yhteenveto

Järjestelmää on testattu pääasiassa kenttäajolla. Mittaus on kestänyt X. Testijakson aikana on kokeiltu virtakatkoa.

Tämän raportin tulokset ovat pääasiassa testaajan havaintoja. Yksikkötestausta harjoiteltu yhden funktion kanssa.

## 2. Testattava järjestelmä

| Kohde | Tieto |
|---|---|
| Laite | Raspberry Pi Pico W |
| Anturi | DHT22 / GP15 |
| Anturi | DS18B20 / GP22 |
| Virtalähde | 5V puhelimen laturilla verkkovirrasta |
| Verkko | Wi-Fi, NTP `pool.ntp.org`, HTTPS AWS:ään |
| Muisti | 5 mittausta |

## 3. Testausmenetelmä

- **Käyttö:** laite on ollut jatkuvassa käytössä 24.11.2026 lähtien ja havainnot on kerätty käytöstä. Testauksen edetessä virheitä poistettu ja rajoja muutettu.
- **Vikatilanteet:** virtakatko ja verkkokatko on kokeiltu käytännössä.
- **Havaintojen lähde:** USB-sarjaporttiloki ja web-sivu.
- **Hyväksymiskriteeri:** laite ei kaadu eikä jumiudu ja mittaus jatkuu kaikissa tilanteissa.

## 4. Testitapaukset ja tulokset

- Virran katkeaminen: ohjelma alkaa alusta.
- WiFi-yhteyden katkeaminen: etsii verkon uudelleen ja jatkaa jäädystä kohdasta useinmiten.
- Tiedoston measurements yksikkötesti suoritettu hyväksytysti.

## 5. Johtopäätökset

Verkkoyhteyden varmistaminen vaatii lisäkehitystä. Akkukäyttöön siirtyminen vaatii tehokkaampaa koodia. Mittaukset toimivat. DS18B20-anturin tulosket ovat riittävän luotettavia ja soveltuvat ohjaamaan aktuaattoreita kotikäytössä.

Yksikkötestaukset olisi hyvä tehdä toiminnan varmistamiseksi.

Laitteen säätämiseen yksinkertainen käyttöliittymä on tarpeen.
