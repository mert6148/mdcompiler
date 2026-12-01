# PHP API ve C Bearer istemcisi

Bu klasördeki `api.php`, Laravel için `ApiController` metodlarını içerir.
`getData`, gelen Bearer token'ı harici veri servisine iletir.
`refreshToken`, gelen refresh token'ı harici OAuth sağlayıcısına iletir.
`auth.c`, mevcut access token ile `getData` endpoint'ini çağıran C istemcisidir.

## Gereksinimler

- Laravel uygulaması (Laravel HTTP Client dahil)
- Harici API için geçerli bir erişim token'ı
- `api.php` içindeki `https://api.example.com/data` adresinin gerçek servis
  adresiyle değiştirilmesi

> Bu dosya tek başına bir Laravel uygulaması veya OAuth sunucusu değildir.
> Token'lar bu uygulamada oluşturulmaz ve gelen access token burada
> doğrulanmaz. Yenileme endpoint'i, refresh isteğini yapılandırılmış harici
> OAuth sağlayıcısına aktarır.

## Route tanımı

`api.php` dosyasını Laravel projesinde
`app/Http/Controllers/ApiController.php` konumuna kopyalayın. Ardından
`routes/api.php` içine bir route tanımlayın:

```php
use App\Http\Controllers\ApiController;
use Illuminate\Support\Facades\Route;

Route::get('/data', [ApiController::class, 'getData']);
Route::post('/token/refresh', [ApiController::class, 'refreshToken']);
```

Laravel'in varsayılan API route öneki kullanılıyorsa endpoint'ler
`GET /api/data` ve `POST /api/token/refresh` olur. Uygulamanızın route
yapılandırmasına göre URL farklı olabilir.

## İstek

İstek gövdesi gerekmez. Erişim token'ını `Authorization` başlığında gönderin:

```http
GET /api/data HTTP/1.1
Host: localhost:8000
Accept: application/json
Authorization: Bearer <access-token>
```

`<access-token>` yerine OAuth sağlayıcınızdan aldığınız token'ı kullanın.
Gerçek token'ları kaynak koda, dokümantasyona veya sürüm kontrolüne eklemeyin.

### PHP ile çağırma örneği

Laravel uygulaması içinden başka bir API'ye istek örneği:

```php
use Illuminate\Support\Facades\Http;

$response = Http::withToken($accessToken)
    ->acceptJson()
    ->get('https://your-app.example.com/api/data');

if ($response->successful()) {
    $data = $response->json();
} else {
    $status = $response->status();
}
```

## Refresh token endpoint'i

`POST /api/token/refresh`, aşağıdaki JSON gövdesini kabul eder:

```json
{
  "refresh_token": "<refresh-token>"
}
```

Laravel ortamında `OAUTH_CLIENT_ID` ve `OAUTH_CLIENT_SECRET` değerlerini
`.env` dosyasında veya deployment ortamında ayarlayın. Bunları sürüm
kontrolüne eklemeyin. Bu endpoint harici OAuth sağlayıcısına
`grant_type=refresh_token` isteği yollar ve başarılı JSON yanıtını aktarır.

| HTTP durumu | Anlamı | Gövde |
| --- | --- | --- |
| `400 Bad Request` | `refresh_token` alanı yok. | `{"error":"Refresh token is required"}` |
| `200 OK` | Harici sağlayıcı token yenilemeyi kabul etti. | Harici sağlayıcının JSON yanıtı |
| `500 Internal Server Error` | Harici sağlayıcı başarısız oldu veya istek sırasında istisna oluştu. | Hata mesajı içeren JSON |

Harici sağlayıcı adresi de örnek değer olan `https://api.example.com/oauth/token`
olarak kodlanmıştır; deployment öncesi gerçek sağlayıcı adresiyle değiştirin.

## C istemcisi

`mdcompiler-auth`, `MDCOMPILER_ACCESS_TOKEN` ortam değişkenindeki mevcut
access token'ı `Authorization: Bearer` başlığıyla gönderir ve API yanıt
gövdesini standart çıktıya yazar. Token URL argümanı olarak verilmez.

Windows'ta CMake ile derleyin:

```powershell
cmake -S . -B build
cmake --build build --config Release --target mdcompiler-auth
$env:MDCOMPILER_ACCESS_TOKEN = "<access-token>"
.\build\Release\mdcompiler-auth.exe https://your-app.example.com/api/data
```

Windows istemcisi WinHTTP kullanır. Linux/macOS'ta libcurl geliştirme
paketini kurup hedefi derleyin:

```sh
cmake -S . -B build
cmake --build build --target mdcompiler-auth
export MDCOMPILER_ACCESS_TOKEN='<access-token>'
./build/mdcompiler-auth https://your-app.example.com/api/data
```

POSIX build'i CMake üzerinden `CURL` paketini bulmalıdır. HTTPS kullanın;
HTTP yalnızca `localhost`, `127.0.0.1` veya `::1` için kabul edilir. İstemci
redirect takip etmez, TLS sertifika doğrulamasını açık tutar ve HTTP durum
kodunu standart hataya yazar. Çıkış kodları: başarılı HTTP yanıtında `0`,
istek/HTTP hatasında `1`, eksik veya hatalı yapılandırmada `2`.

## Yanıtlar

| HTTP durumu | Anlamı | Gövde |
| --- | --- | --- |
| `200 OK` | Harici API başarılı yanıt verdi. | Harici API'nin JSON içeriği |
| `401 Unauthorized` | İstekte Bearer token yok. | `{"error":"Unauthorized"}` |
| `500 Internal Server Error` | Harici API başarısız oldu. | `{"error":"Failed to fetch data from API"}` |
| `500 Internal Server Error` | Harici API isteğinde istisna oluştu. | `{"error":"An error occurred while fetching data"}` |

Harici servisin yanıt şeması bu örnekten belirlenemez; `200` yanıtının
alanları harici API'ye bağlıdır. Harici servisin hata gövdesi istemciye
aktarılmaz, Laravel loglarına yazılır.

## Uygulama notları

- `api.example.com` örnek alan adıdır. Üretim ortamına almadan önce
  `api.php` içindeki hedefi gerçek API adresiyle değiştirin.
- Gelen token'ın bu serviste doğrulandığı varsayılmamalıdır. Endpoint'i
  korumak için Laravel tarafında uygun authentication middleware'i ekleyin.
- Harici API'nin gerektirdiği token scope'larını, token geçerliliğini ve
  refresh token politikalarını sağlayıcınızın yapılandırmasında kontrol edin.
- Üretim kullanımı için HTTP istemcisine bağlantı ve yanıt zaman aşımı
  belirleyin; harici API erişilemiyorsa bekleme süresini sınırlayın.
- Hataların ayrıntıları istemciye verilmez. Log erişimini sınırlandırın ve
  token ya da hassas yanıt gövdelerini loglamayın.
